// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Choosing several folders at once. The native folder dialogs of Windows and of most Linux desktops take one folder
// only, so this is Qt's own dialog with its lists set to extended selection (Ctrl and Shift as in any file manager).
#pragma once

#include <QStringList>

class QFileDialog;
class QWidget;

namespace sillage::app {

// The dialog, not yet shown: a test can drive it, and chooseFolders() runs it.
QFileDialog* makeFolderPicker(QWidget* parent, const QString& title, const QString& start);

// The folders selected in a picker's list, or what was typed in its name field when nothing is selected. QFileDialog
// itself returns a single folder in this mode, whatever the selection, so the selection is read from the list.
QStringList pickedFolders(const QFileDialog* dialog);

// The folders the person picked, or none when the dialog is cancelled.
QStringList chooseFolders(QWidget* parent, const QString& title, const QString& start);

}  // namespace sillage::app
