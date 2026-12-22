// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The profile of a practice, and what changed between two periods. The engine returns figures, never sentences:
// your program words them. Observations and changes need at least 30 shots.
#include "common.h"
#include "sillage/datetime.h"
#include "sillage/engine.h"

int main() {
    using namespace sillage;
    // Invented data: 80 shots in 2023 mostly wide open, 80 in 2024 mostly stopped down.
    DatasetBuilder builder;
    for (int i = 0; i < 160; ++i) {
        const int year = i < 80 ? 2023 : 2024;
        Photo p;
        p.takenAt = Value<std::int64_t>::known(localSecondsFromCivil({year, 1 + i % 12, 1 + i % 28, 9 + i % 10, 0, 0}));
        p.camera = Value<std::string>::known("Camera A");
        p.lens = Value<std::string>::known(year == 2023 ? "35mm" : "85mm");
        p.focalLength35 = Value<double>::known(year == 2023 ? 35 : 85);
        p.aperture = Value<double>::known(year == 2023 ? 2.0 : 5.6);
        builder.add(p);
    }
    Engine engine;
    engine.load(builder.build());

    const Profile all = engine.profile({});
    std::cout << all.shots << " shots over " << all.activeDays << " days\n";
    print("By month", all.byMonth);
    for (const Observation& o : all.observations)
        std::cout << "observation " << o.kind << ": value " << o.value << ", share " << o.share << " of " << o.shots << "\n";

    Filter before, after;
    before.yearFrom = before.yearTo = 2023;
    after.yearFrom = after.yearTo = 2024;
    for (const ProfileChange& change : engine.profileChanges(before, after))
        // A "main_..." change is about names, the others about numbers.
        if (!change.subjectBefore.empty())
            std::cout << "changed " << change.kind << ": " << change.subjectBefore << " -> " << change.subjectAfter << "\n";
        else
            std::cout << "changed " << change.kind << ": " << change.before << " -> " << change.after << "\n";
    return 0;
}
