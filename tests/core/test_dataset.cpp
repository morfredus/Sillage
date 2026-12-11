// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <string>
#include <vector>

#include "check.h"
#include "sillage/dataset.h"

using sillage::Photo;
using sillage::State;
using sillage::Value;

int main() {
    sillage::DatasetBuilder builder;

    Photo a;  // a well documented photo
    a.camera = Value<std::string>::known("Cam A");
    a.rating = Value<std::int32_t>::known(4);
    a.rejected = Value<bool>::known(false);
    a.focalLength = Value<double>::known(35.0);
    a.keywords = Value<std::vector<std::string>>::known({"alpha", "beta"});
    builder.add(a);

    Photo b;  // something provided but unusable, and an empty known list
    b.camera = Value<std::string>::known("Cam B");
    b.rating = Value<std::int32_t>::unusable();
    b.rejected = Value<bool>::known(true);
    b.keywords = Value<std::vector<std::string>>::known({});
    builder.add(b);

    Photo c;  // nothing known except one keyword and the same camera as the first
    c.camera = Value<std::string>::known("Cam A");
    c.keywords = Value<std::vector<std::string>>::known({"beta"});
    builder.add(c);

    builder.setFolderLabel(3, "2016");
    CHECK_EQ(builder.rows(), 3u);

    const sillage::DatasetPtr ds = builder.build();
    CHECK(ds != nullptr);
    CHECK_EQ(ds->rows(), 3u);
    CHECK_EQ(builder.rows(), 0u);  // the builder starts again from empty

    // Three states, kept apart.
    CHECK(ds->rating.known(0));
    CHECK_EQ(ds->rating.value(0), 4);
    CHECK(ds->rating.state(1) == State::Unusable);
    CHECK(ds->rating.state(2) == State::Absent);
    CHECK_EQ(ds->rating.count(State::Known), 1u);
    CHECK_EQ(ds->rating.count(State::Unusable), 1u);
    CHECK_EQ(ds->rating.count(State::Absent), 1u);

    // Booleans keep their value (no std::vector<bool> trap).
    CHECK(ds->rejected.known(0));
    CHECK(!ds->rejected.value(0));
    CHECK(ds->rejected.value(1));
    CHECK(!ds->rejected.known(2));

    // Dictionary: each text once, in order of first appearance.
    CHECK_EQ(ds->camera.dictionary().size(), 2u);
    CHECK_EQ(ds->camera.text(0), std::string("Cam A"));
    CHECK_EQ(ds->camera.text(1), std::string("Cam B"));
    CHECK_EQ(ds->camera.code(2), ds->camera.code(0));
    CHECK(ds->lens.state(0) == State::Absent);
    CHECK(ds->lens.dictionary().empty());

    // Lists: an empty list is known, not absent.
    CHECK(ds->keywords.known(0));
    CHECK_EQ(ds->keywords.codes(0).size(), 2u);
    CHECK(ds->keywords.known(1));
    CHECK(ds->keywords.codes(1).empty());
    CHECK_EQ(ds->keywords.dictionary().size(), 2u);
    CHECK_EQ(ds->keywords.codes(2).front(), ds->keywords.codes(0).back());

    CHECK_EQ(ds->folderLabels.at(3), std::string("2016"));

    // A second dataset does not touch the first one (snapshots are independent).
    Photo d;
    d.camera = Value<std::string>::known("Cam C");
    builder.add(d);
    const sillage::DatasetPtr next = builder.build();
    CHECK_EQ(next->rows(), 1u);
    CHECK_EQ(ds->rows(), 3u);
    CHECK_EQ(ds->camera.dictionary().size(), 2u);
    return TEST_RESULT();
}
