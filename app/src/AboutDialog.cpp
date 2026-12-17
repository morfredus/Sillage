// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "AboutDialog.h"

#include <QtGlobal>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>

#include "sillage/version.h"

namespace sillage::app {

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("About Sillage"));
    auto* icon = new QLabel;
    icon->setPixmap(QPixmap(QStringLiteral(":/icons/sillage-128.png")));
    icon->setAlignment(Qt::AlignTop);
    auto* text = new QLabel;
    text->setTextFormat(Qt::RichText);
    text->setOpenExternalLinks(true);
    text->setWordWrap(true);
    text->setText(
        QStringLiteral("<h2>Sillage %1</h2>").arg(QString::fromLatin1(version())) +
        QStringLiteral("<p>%1</p>").arg(tr("Build: %1").arg(QString::fromLatin1(build()))) +
        QStringLiteral("<p>%1</p>").arg(tr("Analysis of a photographic practice: what was shot with which gear, how it was developed, "
                                          "how complete the metadata is. The photos and their sidecars are only read.")) +
        QStringLiteral("<p>%1</p>").arg(tr("Free software under the GPL-3.0, with a commercial license for products that are sold. "
                                          "No data leaves the computer: the only network request is the new-version check, on by default and switched off in the settings.")) +
        QStringLiteral("<p><a href=\"https://github.com/morfredus/Sillage\">github.com/morfredus/Sillage</a><br>"
                       "<a href=\"https://github.com/morfredus/Sillage/issues\">%1</a></p>").arg(tr("Report a problem or suggest something")) +
        QStringLiteral("<p>Qt %1, SQLite, ExifTool (Phil Harvey).</p>").arg(QString::fromLatin1(qVersion())));
    auto* row = new QHBoxLayout;
    row->addWidget(icon);
    row->addWidget(text, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(row);
    layout->addWidget(buttons);
    setMinimumWidth(560);
    layout->setSizeConstraint(QLayout::SetMinimumSize);  // tall enough for the whole text: no scroll bar
}

}  // namespace sillage::app
