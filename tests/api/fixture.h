// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// A small clean dataset, synthetic, shared by the API tests (no real data).
#pragma once

static const char* const kApiFixture = R"({
  "count": 6,
  "dictionaries": {
    "camera": ["Cam A", "Cam B"], "lens": ["Lens 1", "Lens 2"], "keyword": ["dog", "park"]
  },
  "columns": {
    "taken_at":     ["2020-05-01 10:00:00", "2020-06-01 10:00:00", "2021-01-15 09:00:00", null, "2021-07-04 08:30:00", "2022-03-03 12:00:00"],
    "camera":       [0, 0, 1, 1, null, 0],
    "lens":         [0, 0, 1, 1, null, 0],
    "focal_length": [35, 35, 50, 24, null, 85],
    "iso":          [100, 400, 800, null, 200, 6400],
    "rating":       [3, 5, 3, null, 3, 4],
    "rejected":     [false, false, true, null, false, false],
    "keywords":     [[0, 1], [0], [], null, [1], [0]]
  }
})";
