// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// A developer tool, not a feature: `sillage CATALOG --help-shots DIR` writes the screenshots of the help, one
// folder per language, from a made-up catalog (tools/demo-catalog). Nothing of a real library appears on them.
#pragma once

#include <QString>

namespace sillage::app {

// Returns the number of images written, 0 when the catalog cannot be opened.
int takeHelpShots(const QString& catalog, const QString& outputDir);

}  // namespace sillage::app
