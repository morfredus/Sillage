# Licensing

([Version française](LICENSING.fr.md))

> **Draft.** This policy has not been reviewed by a lawyer yet and the text of the commercial
> license is not published. Until it is, ask before relying on it for a sold product.

The two licenses below apply to the **analysis engine** (`core/`, `providers/`, `index/`, `api/` and the command line), the
part another program can include. The **application** (`app/`, the window) is not offered under the commercial license: it is
GPL-3.0-only only.

The engine is offered under two licenses, at the choice of whoever uses it:

1. **GPL-3.0-only**: the text in [LICENSE](LICENSE). Free to use, study, change and share, with the
   usual condition that software which includes Sillage is distributed under the GPL too.
2. **A commercial license**, for software that cannot or does not want to follow the GPL.

Source files carry `SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial`.

## Who owes what

| Your software | License | Contribution |
|---|---|---|
| Uses the Sillage application as it is | GPL | none |
| Free and open source, GPL-compatible (for example under the AGPL) | GPL | none |
| Free, under a permissive license (MIT, Apache 2.0) | commercial license, granted free of charge | none |
| Free but closed source | commercial license, granted free of charge on request | none |
| **Sold** (one-time purchase) or **offered by subscription** | commercial license | one-time fee or sliding royalty, see [COMMERCIAL-LICENSE.md](COMMERCIAL-LICENSE.md) |
| Personal, internal, educational or research use | GPL | none |

The contribution is due as soon as the end user has to pay to reach a feature that includes the
engine, directly or through a paid tier. Borderline cases (donations, advertising, free edition with
a paid option, a paid hosting service around free software) are decided case by case: ask.

## Calling the engine from a separate program

The GPL applies to software that includes Sillage in its own program (C++ library, C API). A program
that only starts the command line or exchanges JSON with a separate Sillage process is, as commonly
understood, not covered by this condition. The commercial license remains available for anyone who
wants certainty or a different arrangement.

## Contact

Write through the GitHub profile [morfredus](https://github.com/morfredus).
