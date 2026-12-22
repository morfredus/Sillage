// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// You already have the metadata in your own program: hand it over photo by photo. No file, no JSON.
// A field you leave untouched stays "absent": it is never counted as zero.
#include <vector>

#include "common.h"
#include "sillage/datetime.h"
#include "sillage/engine.h"

// Whatever your application already has.
struct MyPhoto {
    std::string date, camera, lens;
    double aperture;  // 0 when you do not know it
};

int main() {
    const std::vector<MyPhoto> mine = {
        {"2024-05-01 10:00:00", "Canon EOS R6", "RF 35mm", 1.8},
        {"2024-05-01 10:05:00", "Canon EOS R6", "RF 35mm", 2.0},
        {"2024-08-12 18:30:00", "Canon EOS R6", "RF 85mm", 0},
    };

    using sillage::Value;
    sillage::DatasetBuilder builder;
    for (const MyPhoto& m : mine) {
        sillage::Photo photo;
        if (const auto when = sillage::parseLocalDateTime(m.date)) photo.takenAt = Value<std::int64_t>::known(*when);
        photo.camera = Value<std::string>::known(m.camera);
        photo.lens = Value<std::string>::known(m.lens);
        if (m.aperture > 0) photo.aperture = Value<double>::known(m.aperture);
        builder.add(photo);
    }

    sillage::Engine engine;
    engine.load(builder.build());

    print("Lenses", engine.count(sillage::Filter{}, sillage::Dim::Lens));
    const sillage::Counts apertures = engine.histogram(sillage::Filter{}, sillage::NumDim::Aperture);
    print("Apertures", apertures);
    std::cout << "  unknown aperture: " << apertures.absent << "\n";
    return 0;
}
