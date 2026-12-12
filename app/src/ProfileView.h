// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "sillage/engine.h"

class QVBoxLayout;

namespace sillage::app {

// The practice of the photographer as the metadata shows it: rhythm, technique, habits, equipment, development.
// It describes what is there and never says what kind of person it makes: the engine computes, this page shows.
class ProfileView : public QWidget {
    Q_OBJECT
public:
    explicit ProfileView(QWidget* parent = nullptr);
    void show(const Engine* engine, const Filter& filter);

protected:
    void changeEvent(QEvent* event) override;

private:
    void refresh();

    const Engine* engine_ = nullptr;
    Filter filter_;
    QWidget* content_ = nullptr;
    QVBoxLayout* contentLayout_ = nullptr;
};

}  // namespace sillage::app
