// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The words a person reads: units, yes and no, months, and the choices offered.
#include <QCoreApplication>
#include <QLocale>

#include "Labels.h"
#include "check.h"
#include "sillage/datetime.h"

using namespace sillage;
using namespace sillage::app;

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));

    CHECK_EQ(formatMeasure(Measure::Count, 1240).toStdString(), std::string("1,240"));
    CHECK_EQ(formatMeasure(Measure::MedianFocalLength, 35).toStdString(), std::string("35 mm"));
    CHECK_EQ(formatMeasure(Measure::MedianAperture, 2.8).toStdString(), std::string("f/2.8"));
    CHECK_EQ(formatMeasure(Measure::MedianIso, 400).toStdString(), std::string("400"));
    CHECK_EQ(formatMeasure(Measure::MedianShutterSpeed, 0.004).toStdString(), std::string("1/250 s"));
    CHECK_EQ(formatMeasure(Measure::MedianShutterSpeed, 2).toStdString(), std::string("2 s"));
    CHECK_EQ(formatMeasure(Measure::AverageRating, 3.25).toStdString(), std::string("3.3"));
    CHECK_EQ(formatMeasure(Measure::EditedRate, 0.5).toStdString(), std::string("50%"));

    CHECK_EQ(categoryLabel(Dim::Rejected, "true").toStdString(), std::string("Yes"));
    CHECK_EQ(categoryLabel(Dim::Edited, "false").toStdString(), std::string("No"));
    CHECK_EQ(categoryLabel(Dim::Month, "8").toStdString(), std::string("Aug"));
    CHECK_EQ(categoryLabel(Dim::Camera, "E-M5").toStdString(), std::string("E-M5"));
    CHECK_EQ(categoryLabel(Dim::Rating, "4").toStdString(), std::string("4"));  // a key kept as the engine wrote it

    // A choice goes into a combo box as an int and comes back as the same thing.
    for (Choice c : countChoices()) {
        CHECK(!choiceName(c).isEmpty());
        if (isNumeric(c)) CHECK_EQ(choiceOf(axisOf(c).num), c);
        else CHECK_EQ(choiceOf(dimOf(c)), c);
    }
    CHECK(axisOf(choiceOf(NumDim::Iso)).numeric);
    CHECK(axisOf(choiceOf(NumDim::Iso)).num == NumDim::Iso);
    CHECK(!axisOf(choiceOf(Dim::Lens)).numeric);
    CHECK(axisOf(choiceOf(Dim::Lens)).dim == Dim::Lens);

    // What cannot be an axis (several values per photo) is not offered as one, but can be counted.
    bool keywordCounted = false, keywordAxis = false;
    for (Choice c : countChoices()) keywordCounted |= c == choiceOf(Dim::Keyword);
    for (Choice c : axisChoices()) keywordAxis |= c == choiceOf(Dim::Keyword);
    CHECK(keywordCounted);
    CHECK(!keywordAxis);

    // A group summary: every label has a value, a value nobody has is told so and is never a zero.
    DatasetBuilder b;
    for (int i = 0; i < 3; ++i) {
        Photo p;
        p.takenAt = Value<std::int64_t>::known(*parseLocalDateTime("2020-05-01"));
        p.focalLength = Value<double>::known(i == 2 ? 50 : 35);
        p.shutterSpeedS = Value<double>::known(0.004);
        p.lens = Value<std::string>::known("Lens A");
        p.edited = Value<bool>::known(i == 0);
        p.editedAny = Value<bool>::known(i == 0);
        b.add(p);
    }
    const DatasetPtr ds = b.build();
    const Summary summary = summarize(*ds, selectAll(*ds));
    const QStringList labels = summaryLabels(), values = summaryValues(summary);
    CHECK_EQ(labels.size(), values.size());
    CHECK_EQ(values[0].toStdString(), std::string("3"));
    CHECK_EQ(values[1].toStdString(), std::string("35 mm"));
    CHECK_EQ(values[4].toStdString(), std::string("1/250 s"));
    CHECK_EQ(values[2].toStdString(), std::string("no data"));  // no aperture anywhere: not "f/0"
    CHECK_EQ(values[5].toStdString(), std::string("no data"));  // no rating
    CHECK_EQ(values[6].toStdString(), std::string("33%"));      // one edited photo of three
    CHECK(values[11].startsWith("Lens A (3)"));
    CHECK_EQ(values[12].toStdString(), std::string("no data"));  // no keyword list
    CHECK_EQ(knownText(summary.focalLength).toStdString(), std::string("known on 3 of 3 photos"));
    CHECK_EQ(knownText(summary.aperture).toStdString(), std::string("known on 0 of 3 photos"));

    CHECK_EQ(fieldName("taken_at").toStdString(), std::string("Capture date"));
    CHECK_EQ(groupName("development").toStdString(), std::string("Development"));
    CHECK_EQ(fieldName("something_new").toStdString(), std::string("something_new"));  // an unknown field is shown as it is

    for (Measure m : measures()) CHECK(!measureName(m).isEmpty());
    for (Dim d : filterDims()) CHECK(!dimName(d).isEmpty());
    return TEST_RESULT();
}
