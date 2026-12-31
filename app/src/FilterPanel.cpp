// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "FilterPanel.h"

#include <algorithm>
#include <map>
#include <optional>

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QInputDialog>
#include <QMessageBox>
#include <QSettings>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "Labels.h"

namespace sillage::app {

namespace {

// A group (top level) holds a Dim, or kFlagGroup; a value (child) holds its own Dim, its key and the plain text the search
// looks into (the shown text also carries the count).
constexpr int kDimRole = Qt::UserRole;
constexpr int kKeyRole = Qt::UserRole + 1;
constexpr int kCountRole = Qt::UserRole + 2;
constexpr int kLabelRole = Qt::UserRole + 3;
constexpr int kFlagGroup = -1;  // Picked and Rejected under one title, as the cataloguers do
constexpr int kFileGroup = -2;  // the state of the file itself: unreadable

// The filters a person keeps, by name, as the JSON of the engine: {"Mes boitiers": "{...}", ...}. Kept in order of the names.
const QString kSavedKey = QStringLiteral("filters/saved");


// Where a long list is worth a search box: a catalog holds dozens of cameras and lenses. The other groups have a few values.
bool searchable(int group) {
    return group == static_cast<int>(Dim::Camera) || group == static_cast<int>(Dim::Lens) || group == static_cast<int>(Dim::FileType);
}

bool isValue(const QTreeWidgetItem* child) { return child->data(0, kKeyRole).isValid(); }

// The values of a group, whether they sit right under its title or one level down (the cameras under their make).
QList<QTreeWidgetItem*> valueItems(QTreeWidgetItem* group) {
    QList<QTreeWidgetItem*> out;
    for (int j = 0; j < group->childCount(); ++j) {
        QTreeWidgetItem* child = group->child(j);
        if (isValue(child)) {
            out.append(child);
        } else {
            for (int k = 0; k < child->childCount(); ++k)
                if (isValue(child->child(k))) out.append(child->child(k));
        }
    }
    return out;
}

QString groupName(int group) {
    if (group == kFlagGroup) return FilterPanel::tr("Flag");
    if (group == kFileGroup) return FilterPanel::tr("File state");
    return dimName(static_cast<Dim>(group));
}

}  // namespace

FilterPanel::FilterPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    // A little room around the panel: the year boxes must not touch the edge of the window.
    layout->setContentsMargins(8, 6, 6, 6);

    // The filters kept by name come first: applying one is the quickest way in.
    saved_ = new QComboBox;
    layout->addWidget(saved_);
    auto* savedButtons = new QHBoxLayout;
    save_ = new QPushButton;
    rename_ = new QPushButton;
    delete_ = new QPushButton;
    savedButtons->addWidget(save_);
    savedButtons->addWidget(rename_);
    savedButtons->addWidget(delete_);
    layout->addLayout(savedButtons);

    auto* years = new QHBoxLayout;
    yearLabel_ = new QLabel;
    from_ = new QComboBox;
    to_ = new QComboBox;
    years->addWidget(yearLabel_);
    years->addWidget(from_, 1);
    years->addWidget(to_, 1);
    layout->addLayout(years);

    auto* focal = new QHBoxLayout;
    focalLabel_ = new QLabel;
    focalFrom_ = new QSpinBox;
    focalTo_ = new QSpinBox;
    layout->addWidget(focalLabel_);  // on its own line: beside the boxes it widens the whole window
    for (QSpinBox* box : {focalFrom_, focalTo_}) {
        box->setRange(0, 9999);
        box->setSuffix(QStringLiteral(" mm"));
        box->setKeyboardTracking(false);  // typing "400" filters once, not at 4, 40 and 400
        box->setEnabled(false);
        focal->addWidget(box, 1);
        connect(box, qOverload<int>(&QSpinBox::valueChanged), this, [this] { if (!populating_) emit changed(); });
    }
    layout->addLayout(focal);
    focal35_ = new QCheckBox;
    focal35_->setEnabled(false);
    layout->addWidget(focal35_);
    connect(focal35_, &QCheckBox::toggled, this, [this] {
        if (!populating_ && (focalFrom_->value() > 0 || focalTo_->value() > 0)) emit changed();
    });

    tree_ = new QTreeWidget;
    tree_->setHeaderHidden(true);
    layout->addWidget(tree_, 1);

    reset_ = new QPushButton;
    layout->addWidget(reset_);

    connect(tree_, &QTreeWidget::itemChanged, this, [this] {
        if (populating_) return;
        refreshTitles();
        emit changed();
    });
    connect(from_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { if (!populating_) emit changed(); });
    connect(to_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { if (!populating_) emit changed(); });
    connect(reset_, &QPushButton::clicked, this, &FilterPanel::reset);
    connect(saved_, qOverload<int>(&QComboBox::activated), this, &FilterPanel::applySaved);
    connect(save_, &QPushButton::clicked, this, &FilterPanel::saveCurrent);
    connect(rename_, &QPushButton::clicked, this, &FilterPanel::renameSaved);
    connect(delete_, &QPushButton::clicked, this, &FilterPanel::deleteSaved);
    retranslate();
}

void FilterPanel::setEngine(const Engine* engine) {
    engine_ = engine;
    populate();
}

void FilterPanel::populate() {
    // What was checked, to check it again once the list is rebuilt (the words may have changed with the language).
    QSet<QPair<int, QString>> checked;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        for (const QTreeWidgetItem* value : valueItems(tree_->topLevelItem(i)))
            if (value->checkState(0) == Qt::Checked) checked.insert({value->data(0, kDimRole).toInt(), value->data(0, kKeyRole).toString()});
    }
    const int yearFrom = from_->currentData().toInt(), yearTo = to_->currentData().toInt();  // 0 stands for "any"
    // The groups the person opened stay open when the list is rebuilt (after an indexing pass, a language change...).
    QSet<int> expanded;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i)
        if (tree_->topLevelItem(i)->isExpanded()) expanded.insert(tree_->topLevelItem(i)->data(0, kDimRole).toInt());

    populating_ = true;
    tree_->clear();
    for (QWidget* w : {static_cast<QWidget*>(focalFrom_), static_cast<QWidget*>(focalTo_), static_cast<QWidget*>(focal35_)})
        w->setEnabled(engine_ && engine_->dataset());
    const QLocale locale;
    if (engine_ && engine_->dataset()) {
        const auto addValue = [&](QTreeWidgetItem* top, Dim dim, const std::string& rowKey, const QString& label, std::size_t count) {
            auto* child = new QTreeWidgetItem(top);
            const QString key = QString::fromStdString(rowKey);
            child->setData(0, kDimRole, static_cast<int>(dim));
            child->setData(0, kKeyRole, key);
            child->setData(0, kCountRole, static_cast<qulonglong>(count));
            child->setData(0, kLabelRole, label);
            child->setText(0, QStringLiteral("%1  (%2)").arg(label, locale.toString(static_cast<qulonglong>(count))));
            child->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
            child->setCheckState(0, checked.contains({static_cast<int>(dim), key}) ? Qt::Checked : Qt::Unchecked);
        };
        for (Dim dim : filterDims()) {
            if (dim == Dim::Picked) continue;  // shown with Rejected, under "Flag"
            if (dim == Dim::Rejected || dim == Dim::Unreadable) {
                // One title with its boxes (two flags, as the cataloguers show them; the unreadable files): only the photos that
                // carry the mark are of interest.
                auto* top = new QTreeWidgetItem(tree_);
                // The boxes are always there, even when the catalog holds no photo with that mark yet.
                const bool flags = dim == Dim::Rejected;
                top->setData(0, kDimRole, flags ? kFlagGroup : kFileGroup);
                for (Dim flag : flags ? std::vector<Dim>{Dim::Picked, Dim::Rejected} : std::vector<Dim>{Dim::Unreadable}) {
                    std::size_t n = 0;
                    for (const CountRow& row : engine_->count(Filter{}, flag).rows)
                        if (row.label == "true") n = row.count;
                    addValue(top, flag, "true", dimName(flag), n);
                }
                continue;
            }
            const Counts counts = engine_->count(Filter{}, dim);
            if (counts.rows.empty()) continue;
            auto* top = new QTreeWidgetItem(tree_);
            top->setData(0, kDimRole, static_cast<int>(dim));
            if (dim == Dim::Source)
                top->setToolTip(0, tr("The program whose sidecar gave the photo its metadata: the best ranked one when there are several, or "
                                      "the most recent (see Preferences). \"darktable\" is a .xmp that darktable wrote, \"xmp\" any other .xmp, "
                                      "\"file\" the XMP inside the image itself."));
            if (searchable(static_cast<int>(dim))) {
                // The first row is the search box: no value, no check; it narrows the list, it does not filter the photos.
                auto* row = new QTreeWidgetItem(top);
                row->setFlags(Qt::ItemIsEnabled);
                auto* box = new QLineEdit;
                box->setClearButtonEnabled(true);
                box->setPlaceholderText(tr("Search"));
                box->setText(searches_.value(static_cast<int>(dim)));
                tree_->setItemWidget(row, 0, box);
                connect(box, &QLineEdit::textChanged, this, [this, top, dim](const QString& text) {
                    searches_[static_cast<int>(dim)] = text;
                    applySearch(top);
                });
            }
            if (dim == Dim::Camera) {
                // The cameras under their make, when the catalog knows the make of some: ticking a make ticks its cameras. The
                // cameras with no known make are together under "Unknown make", last.
                std::map<std::string, std::string> makeOf;
                const DatasetPtr ds = engine_->dataset();
                for (std::size_t i = 0; i < ds->rows(); ++i)
                    if (ds->camera.known(i) && ds->make.known(i)) makeOf.emplace(ds->camera.text(i), ds->make.text(i));
                // A catalog that knows the make of no camera keeps the flat list; otherwise the others go under "Unknown make".
                const bool anyMake = !makeOf.empty();
                const std::string unknownMake;  // an empty make never comes from the engine: the key of the group
                std::map<std::string, QTreeWidgetItem*> brands;
                std::map<std::string, std::size_t> brandCount;
                for (const CountRow& row : counts.rows) {
                    const auto make = makeOf.find(row.label);
                    QTreeWidgetItem* parent = top;
                    if (make != makeOf.end() || anyMake) {
                        const std::string& name = make != makeOf.end() ? make->second : unknownMake;
                        QTreeWidgetItem*& brand = brands[name];
                        if (!brand) {
                            brand = new QTreeWidgetItem(top);
                            brand->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
                            brand->setData(0, kLabelRole, name.empty() ? tr("Unknown make") : QString::fromStdString(name));
                            brand->setCheckState(0, Qt::Unchecked);
                        }
                        brandCount[name] += row.count;
                        parent = brand;
                    }
                    addValue(parent, dim, row.label, QString::fromStdString(row.label), row.count);  // under its make: the make is not said twice
                }
                if (const auto none = brands.find(unknownMake); none != brands.end()) {
                    top->removeChild(none->second);  // the cameras of unknown make come last
                    top->addChild(none->second);
                }
                for (const auto& b : brands) {
                    b.second->setText(0, QStringLiteral("%1  (%2)").arg(b.second->data(0, kLabelRole).toString(), locale.toString(static_cast<qulonglong>(brandCount[b.first]))));
                    for (int k = 0; k < b.second->childCount(); ++k)
                        if (b.second->child(k)->checkState(0) == Qt::Checked) b.second->setExpanded(true);
                }
            } else {
                for (const CountRow& row : counts.rows) addValue(top, dim, row.label, categoryLabel(dim, row.label), row.count);
            }
            applySearch(top);
        }
        // The years on offer are the ones the catalog holds, in order; the first line of each list stands for "no limit".
        const std::vector<int> years = engine_->years();
        for (QComboBox* box : {from_, to_}) {
            box->clear();
            box->addItem(tr("any"), 0);
            for (int y : years) box->addItem(QString::number(y), y);
            box->setEnabled(!years.empty());
        }
        if (from_->findData(yearFrom) >= 0) from_->setCurrentIndex(from_->findData(yearFrom));
        if (to_->findData(yearTo) >= 0) to_->setCurrentIndex(to_->findData(yearTo));
    } else {
        for (QComboBox* box : {from_, to_}) {
            box->clear();
            box->setEnabled(false);
        }
    }
    for (int i = 0; i < tree_->topLevelItemCount(); ++i)
        tree_->topLevelItem(i)->setExpanded(expanded.contains(tree_->topLevelItem(i)->data(0, kDimRole).toInt()));
    populating_ = false;
    refreshTitles();
}

void FilterPanel::applySearch(QTreeWidgetItem* group) {
    const QString text = searches_.value(group->data(0, kDimRole).toInt()).trimmed();
    for (int j = 0; j < group->childCount(); ++j) {
        QTreeWidgetItem* child = group->child(j);
        if (isValue(child)) {
            child->setHidden(!text.isEmpty() && !child->data(0, kLabelRole).toString().contains(text, Qt::CaseInsensitive));
        } else if (child->childCount() > 0) {
            // A make: its name shows all its cameras; otherwise only the cameras that match, and the make hides when none does.
            const bool makeMatches = text.isEmpty() || child->data(0, kLabelRole).toString().contains(text, Qt::CaseInsensitive);
            bool any = false;
            for (int k = 0; k < child->childCount(); ++k) {
                QTreeWidgetItem* model = child->child(k);
                const bool hide = !makeMatches && !model->data(0, kLabelRole).toString().contains(text, Qt::CaseInsensitive);
                model->setHidden(hide);
                any = any || !hide;
            }
            child->setHidden(!any);
            if (!text.isEmpty() && any) child->setExpanded(true);
        }
    }
}

void FilterPanel::refreshTitles() {
    // Rewriting a title is not the person changing the filter.
    const QSignalBlocker blocker(tree_);
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* top = tree_->topLevelItem(i);
        int n = 0;
        // A value the search hides is still checked, and still counts: the title tells what the filter holds.
        for (const QTreeWidgetItem* value : valueItems(top)) n += value->checkState(0) == Qt::Checked;
        const QString name = groupName(top->data(0, kDimRole).toInt());
        top->setText(0, n > 0 ? QStringLiteral("%1 (%2)").arg(name).arg(n) : name);
        QFont font = tree_->font();
        font.setBold(n > 0);
        top->setFont(0, font);
    }
}

Filter FilterPanel::filter() const {
    Filter f;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        for (const QTreeWidgetItem* child : valueItems(tree_->topLevelItem(i)))
            if (child->checkState(0) == Qt::Checked)
                f.categories[static_cast<Dim>(child->data(0, kDimRole).toInt())].push_back(child->data(0, kKeyRole).toString().toStdString());
    }
    if (from_->currentData().toInt() > 0) f.yearFrom = from_->currentData().toInt();
    if (to_->currentData().toInt() > 0) f.yearTo = to_->currentData().toInt();
    // Half a millimetre on each side: a 199.8 mm is shown as 200 mm and must pass "200".
    if (const int lo = focalFrom_->value(), hi = focalTo_->value(); lo > 0 || hi > 0)
        f.ranges[focal35_->isChecked() ? NumDim::FocalLength35 : NumDim::FocalLength] = {
            {lo > 0 ? lo - 0.5 : 0.0, hi > 0 ? hi + 0.5 : kFocalNoLimit, {}}};
    return f;
}

void FilterPanel::reset() {
    populating_ = true;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* top = tree_->topLevelItem(i);
        for (QTreeWidgetItem* value : valueItems(top)) value->setCheckState(0, Qt::Unchecked);
        if (top->childCount() > 0 && !isValue(top->child(0)))
            if (auto* box = qobject_cast<QLineEdit*>(tree_->itemWidget(top->child(0), 0))) box->clear();  // also empties searches_
    }
    from_->setCurrentIndex(0);
    to_->setCurrentIndex(0);
    focalFrom_->setValue(0);
    focalTo_->setValue(0);
    focal35_->setChecked(false);
    saved_->setCurrentIndex(0);
    populating_ = false;
    refreshTitles();
    emit changed();
}

QStringList FilterPanel::savedNames() {
    QStringList names = QSettings().value(kSavedKey).toMap().keys();
    names.sort(Qt::CaseInsensitive);
    return names;
}

QStringList FilterPanel::setFilter(const Filter& filter) {
    // What the filter names and the panel does not list: the values first, found again below as the boxes are walked.
    QSet<QPair<int, QString>> wanted;
    for (const auto& entry : filter.categories)
        for (const std::string& key : entry.second) wanted.insert({static_cast<int>(entry.first), QString::fromStdString(key)});
    QStringList missing;

    populating_ = true;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* top = tree_->topLevelItem(i);
        for (QTreeWidgetItem* child : valueItems(top)) {
            const QPair<int, QString> id{child->data(0, kDimRole).toInt(), child->data(0, kKeyRole).toString()};
            const bool on = wanted.contains(id);
            child->setCheckState(0, on ? Qt::Checked : Qt::Unchecked);
            wanted.remove(id);
        }
    }
    for (const auto& gone : wanted)
        missing << QStringLiteral("%1: %2").arg(dimName(static_cast<Dim>(gone.first)), categoryLabel(static_cast<Dim>(gone.first), gone.second.toStdString()));
    missing.sort(Qt::CaseInsensitive);
    // A year the catalog does not hold gives "any" rather than a limit nobody can see, and is named too.
    const auto pick = [&](QComboBox* box, const std::optional<int>& year) {
        const int at = box->findData(year.value_or(0));
        if (year && at < 0) missing << tr("Year: %1").arg(*year);
        box->setCurrentIndex(std::max(0, at));
    };
    pick(from_, filter.yearFrom);
    pick(to_, filter.yearTo);
    focalFrom_->setValue(0);
    focalTo_->setValue(0);
    focal35_->setChecked(false);
    for (NumDim dim : {NumDim::FocalLength, NumDim::FocalLength35}) {
        const auto it = filter.ranges.find(dim);
        if (it == filter.ranges.end() || it->second.empty()) continue;
        const Range& r = it->second.front();
        focalFrom_->setValue(r.min > 0 ? qRound(r.min + 0.5) : 0);
        focalTo_->setValue(r.max < kFocalNoLimit ? qRound(r.max - 0.5) : 0);
        focal35_->setChecked(dim == NumDim::FocalLength35);
    }
    populating_ = false;
    refreshTitles();
    emit changed();
    return missing;
}

void FilterPanel::refreshSaved() {
    const QString keep = saved_->currentData().toString();
    const QSignalBlocker blocker(saved_);
    saved_->clear();
    saved_->addItem(tr("Saved filters"), QString());  // the title line: choosing it changes nothing
    for (const QString& name : savedNames()) saved_->addItem(name, name);
    saved_->setCurrentIndex(std::max(0, saved_->findData(keep)));
    rename_->setEnabled(saved_->currentIndex() > 0);
    delete_->setEnabled(saved_->currentIndex() > 0);
}

void FilterPanel::applySaved() {
    rename_->setEnabled(saved_->currentIndex() > 0);
    delete_->setEnabled(saved_->currentIndex() > 0);
    const QString name = saved_->currentData().toString();
    if (!name.isEmpty()) applyNamed(name);
}

bool FilterPanel::applySavedByName(const QString& name) {
    if (!applyNamed(name)) return false;
    const QSignalBlocker blocker(saved_);  // the list shows the filter that was applied
    saved_->setCurrentIndex(std::max(0, saved_->findData(name)));
    rename_->setEnabled(saved_->currentIndex() > 0);
    delete_->setEnabled(saved_->currentIndex() > 0);
    return true;
}

bool FilterPanel::applyNamed(const QString& name) {
    Filter f;
    std::string why;
    if (!filterFromJson(QSettings().value(kSavedKey).toMap().value(name).toString().toStdString(), f, &why)) {
        QMessageBox::warning(this, tr("Saved filters"), tr("The filter \"%1\" cannot be read: %2").arg(name, QString::fromStdString(why)));
        return false;
    }
    const QStringList missing = setFilter(f);
    // The rest of the filter is applied; the person must know it is not whole.
    if (!missing.isEmpty())
        QMessageBox::information(this, tr("Saved filters"),
                                 tr("The filter \"%1\" names values this catalog does not hold, so they are left out:\n\n%2").arg(name, missing.join(QLatin1Char('\n'))));
    return true;
}

void FilterPanel::saveCurrent() {
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Save the filter"), tr("Name of the filter:"), QLineEdit::Normal, saved_->currentData().toString(), &ok).trimmed();
    if (!ok || name.isEmpty()) return;
    QSettings settings;
    QVariantMap all = settings.value(kSavedKey).toMap();
    if (all.contains(name) && QMessageBox::question(this, tr("Save the filter"), tr("A filter named \"%1\" exists. Replace it?").arg(name)) != QMessageBox::Yes) return;
    all.insert(name, QString::fromStdString(filterToJson(filter())));
    settings.setValue(kSavedKey, all);
    refreshSaved();
    saved_->setCurrentIndex(saved_->findData(name));
    rename_->setEnabled(true);
    delete_->setEnabled(true);
}

void FilterPanel::renameSaved() {
    const QString old = saved_->currentData().toString();
    if (old.isEmpty()) return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename the filter"), tr("New name:"), QLineEdit::Normal, old, &ok).trimmed();
    if (!ok || name.isEmpty() || name == old) return;
    QSettings settings;
    QVariantMap all = settings.value(kSavedKey).toMap();
    if (all.contains(name) && QMessageBox::question(this, tr("Rename the filter"), tr("A filter named \"%1\" exists. Replace it?").arg(name)) != QMessageBox::Yes) return;
    all.insert(name, all.take(old));
    settings.setValue(kSavedKey, all);
    refreshSaved();
    saved_->setCurrentIndex(saved_->findData(name));
    rename_->setEnabled(true);
    delete_->setEnabled(true);
}

void FilterPanel::deleteSaved() {
    const QString name = saved_->currentData().toString();
    if (name.isEmpty() || QMessageBox::question(this, tr("Delete the filter"), tr("Delete the filter \"%1\"?").arg(name)) != QMessageBox::Yes) return;
    QSettings settings;
    QVariantMap all = settings.value(kSavedKey).toMap();
    all.remove(name);
    settings.setValue(kSavedKey, all);
    refreshSaved();
}

void FilterPanel::retranslate() {
    yearLabel_->setText(tr("Years:"));
    reset_->setText(tr("Clear filters"));
    focalLabel_->setText(tr("Focal length:"));
    focal35_->setText(tr("35 mm equivalent"));
    focalFrom_->setSpecialValueText(tr("any"));
    focalTo_->setSpecialValueText(tr("any"));
    save_->setText(tr("Save..."));
    rename_->setText(tr("Rename..."));
    delete_->setText(tr("Delete"));
    refreshSaved();
    populate();
}

void FilterPanel::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && tree_) retranslate();
    if (event->type() == QEvent::FontChange && tree_) refreshTitles();  // the bold titles are fonts of their own
    QWidget::changeEvent(event);
}

}  // namespace sillage::app
