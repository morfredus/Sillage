// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The words a person reads. The engine answers with neutral keys ("true", "8", "xmp") and numbers; this is the one
// place that turns them into text, in the language of the window.
#pragma once

#include <string>

#include <QString>
#include <QVector>

#include "sillage/analysis.h"
#include "sillage/dataset.h"

namespace sillage::app {

// A way to group photos: a category of the engine, or the buckets of a number. Stored in a combo box as one int.
using Choice = int;
Choice choiceOf(Dim dim);
Choice choiceOf(NumDim num);
Axis axisOf(Choice choice);
bool isNumeric(Choice choice);
bool isFocal(Choice choice);  // a grouping by focal length, which can be shown with detailed short focals
Dim dimOf(Choice choice);
QString choiceName(Choice choice);

// What the person can group a count by, and what can be an axis of the cross matrix (a photo may have several
// keywords or labels, so those cannot be an axis).
QVector<Choice> countChoices();
QVector<Choice> axisChoices();
// What can narrow the selection: the categories listed one by one in the filter panel.
QVector<Dim> filterDims();

QString dimName(Dim dim);
QString measureName(Measure measure);
QVector<Measure> measures();

// A value of a category as a person reads it: a month name, Yes or No, else the engine's own text.
QString keyLabel(const std::string& key);
QString categoryLabel(Dim dim, const std::string& key);
// The make of each camera of the catalog now open, so that a camera reads "Nikon Z6" wherever it is listed. Called when a catalog loads.
void setCameraMakes(const Dataset& dataset);
// A camera with its make in front, unless the model already starts with it ("Canon EOS R5" stays so).
QString cameraLabel(const std::string& model);
// What a filter keeps, in words: "Camera: X-T5, Z6; Years: 2019-2024". Empty when it keeps everything.
QString filterText(const Filter& filter);

// The fields and groups of the data quality report, named as the engine names them ("taken_at", "development").
QString fieldName(const std::string& field);
QString groupName(const std::string& group);

// The rows of a group summary, in a fixed order: labels and, for one summary, the text of each value. A value that
// no photo of the group has is told so ("no data"), never written as zero.
QStringList summaryLabels();
QStringList summaryValues(const Summary& summary);
// The same row with how many photos had the information, for a tooltip: "known on 120 of 400 photos".
QString knownText(const Stat& stat);
// A statistic as text: the value with its unit, or "no data" when no photo of the group has the information.
QString statLabel(Measure measure, const Stat& stat);

// The upper bound of a focal length filter with no upper bound (JSON has no infinity).
inline constexpr double kFocalNoLimit = 1e9;

// A measure with its unit: "1 240", "35 mm", "f/2.8", "1/250 s", "42%".
QString formatMeasure(Measure measure, double value);

}  // namespace sillage::app
