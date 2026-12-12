# Sillage

*Read in another language: **English** (this document) · [Français](README.fr.md).*

[![Version](https://img.shields.io/badge/version-0.10.0--beta.2-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Build](https://img.shields.io/badge/CMake-3.21+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only%20or%20commercial-blue)

**Sillage helps a photographer read their own practice from the data of their library.** It goes
beyond counting photos: cameras and lenses, focal lengths and settings, how habits and gear change
over the years, what was developed, rejected or rated, and how complete the metadata really is.

It is made of two parts that never mix:

- **the engine**, written in standard C++17 without Qt, which holds every rule: reading metadata
  and sidecars, merging sources, statistics, filters, comparisons, data quality;
- **the application** (Qt 6 Widgets, Windows and Linux), which only presents what the engine returns.

The same engine can be called from C++, from the C API, with JSON messages or from the command line,
so another software can embed all of it without rewriting a rule.

> **Status: engine, an application and its packages (0.10.0-beta.2).** The engine reads a dataset or a catalog, filters, counts,
> builds histograms, cross tabulations, group summaries and a data quality report, and answers through
> C++, a C interface, JSON and the `sillage-cli` command line. Its results are checked against the Photo
> page of morfAnalytics. It indexes photo folders on its own (ExifTool, the sidecars of darktable, generic
> XMP, Lightcraft, DxO PhotoLab and RawTherapee, the context file of each folder) into a catalog that morfPhoto can
> read too. The application (Qt 6 Widgets, English and French, built on request) opens a catalog and offers
> filters, counts and histograms, a cross table drawn as a heat map, the data quality report and a comparison
> of two groups, and indexes photo folders from its window; it has an illustrated help, a new-version check (off by default) and a right-click "Add to Sillage" on folders; it calculates nothing itself. See [docs/en/APP.md](docs/en/APP.md), [docs/en/API.md](docs/en/API.md) and
> [docs/en/INDEXING.md](docs/en/INDEXING.md).

## Principles

- **The photographer owns the data.** Photos and sidecars are never modified. No telemetry, no cloud.
- **One implementation of every rule.** The application, the command line and any host software use
  the same engine.
- **Light to embed.** The engine has no dependency, builds without Qt, and takes only the data the
  host already knows.
- **Honest about missing data.** A value is known, missing or unreadable, and statistics never treat
  the last two as zero.

## Build

```bash
cmake --preset linux && cmake --build --preset linux      # or --preset mingw on Windows (MSYS2 UCRT64)
ctest --preset linux
```

## License

Sillage is offered under two licenses, at the choice of whoever uses it: **GPL-3.0-only** or a
**commercial license**. Free software and free products owe nothing; software that is sold, once or
by subscription, takes the commercial license. The details are in [LICENSING.md](LICENSING.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Security reports: [SECURITY.md](SECURITY.md).
