// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "ProfileReport.h"
#include "sillage/engine.h"

class QComboBox;
class QGroupBox;
class QLabel;
class QVBoxLayout;

namespace sillage::app {

// The practice of the photographer as the metadata shows it: rhythm, technique, habits, equipment, development.
// It describes what is there and never says what kind of person it makes: the engine computes, this page shows.
class ProfileView : public QWidget {
    Q_OBJECT
public:
    explicit ProfileView(QWidget* parent = nullptr);
    void show(const Engine* engine, const Filter& filter);
    // The page as the PDF report takes it: what the widgets show, in order (empty before a catalog is open).
    QVector<ReportBlock> reportBlocks() const { return blocks_; }

signals:
    // A bar was clicked: the rows it counts (shots, so a RAW and its JPEG are one), and how to name them.
    void filesRequested(const QString& what, const sillage::Selection& rows);

protected:
    void changeEvent(QEvent* event) override;

private:
    void refresh();
    void retranslate();
    void fillYears();
    void record(QWidget* w);
    Filter periodFilter(const QComboBox* from, const QComboBox* to) const;

    const Engine* engine_ = nullptr;
    Filter filter_;
    QGroupBox* periods_ = nullptr;  // two periods compared on the page: a year range each, the other filters shared
    QComboBox* aFrom_ = nullptr;
    QComboBox* aTo_ = nullptr;
    QComboBox* bFrom_ = nullptr;
    QComboBox* bTo_ = nullptr;
    QLabel* aLabel_ = nullptr;
    QLabel* bLabel_ = nullptr;
    QLabel* toA_ = nullptr;
    QLabel* toB_ = nullptr;
    QGroupBox* contexts_ = nullptr;  // the contexts compared on the page, side by side
    QLabel* contextsNote_ = nullptr;
    QWidget* content_ = nullptr;
    QVector<ReportBlock> blocks_;
    QVBoxLayout* contentLayout_ = nullptr;
};

}  // namespace sillage::app
