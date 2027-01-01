<p align="center"><img src="assets/sillage-logo.svg" alt="Sillage - Photo Library Analysis" width="420"></p>

# Sillage - Photo Library Analysis

*Read in another language: **English** (this document) · [Français](README.fr.md).*

[![Version](https://img.shields.io/badge/version-0.26.0--beta.1-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Build](https://img.shields.io/badge/CMake-3.22+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only%20or%20commercial-blue)

**Sillage helps a photographer read their own practice from the data of their library.** It goes
beyond counting photos: cameras and lenses, focal lengths and settings, how habits and gear change
over the years, what was developed, rejected or rated, and how complete the metadata really is.

It is made of two parts that never mix, and **you can take the engine without the application**:

- **the engine**, written in standard C++17 without Qt and with no user interface, which holds every
  rule: reading metadata and sidecars, merging sources, statistics, filters, comparisons, data quality.
  It stands on its own: it builds, runs and is tested without Qt installed;
- **the application** (Qt 6 Widgets, Windows and Linux), which is one client of the engine among
  others (the command line and the software that embeds it are the other ones): it only presents what
  the engine returns.

**The engine is made to be embedded, whatever the interface.** It has no Qt, no window, no network and
no process of its own: another software (a service, a web back end, a desktop tool) links it as a library
and gets indexing, filters and statistics without rewriting a rule, and draws the results its own way.
It can be called from C++, from the C API, with JSON messages or from the command line. The application
is an option of the build (`SILLAGE_BUILD_APP`, off by default): `cmake --preset linux` builds the engine
and its tests alone. This is not a
promise on paper: the engine runs inside **morfPhoto**, a long-running photo catalog service, which
indexes and answers through it, and **morfAnalytics** draws its pages from the answers. See
[docs/en/INTEGRATION.md](docs/en/INTEGRATION.md).

<p align="center"><img src="app/help/img/en/counts.png" alt="The main window of Sillage: filters on the left, counts of photos by camera on the right" width="820"></p>

## Download

The packages are on the [releases page](https://github.com/morfredus/Sillage/releases): an installer or a portable
archive for Windows, a `.deb` (x86-64 and ARM64) or an AppImage for Linux. The Linux packages are signed; how to check
them is in [docs/en/PACKAGING.md](docs/en/PACKAGING.md). Indexing a library needs
[ExifTool](https://exiftool.org) (shipped in the Windows packages, recommended by the `.deb`). Nothing leaves the computer: the only network request is the new-version check (on by default,
switched off in the settings).

These packages are the application. The engine alone is not a download: a host takes it from the source, by cloning
this repository or by vendoring the folders it needs, as morfPhoto does (see
[docs/en/INTEGRATION.md](docs/en/INTEGRATION.md)).

## Status

**0.26.0-beta.1, a pre-release.**

What exists today:

- **The engine** reads a dataset or a catalog and answers through C++, a C interface, JSON and the `sillage-cli`
  command line: filters, counts, histograms, cross tables, group summaries and a data quality report. Its results are
  checked against the Photo page of morfAnalytics.
- **Indexing**: it reads photo folders on its own (ExifTool, the sidecars of darktable, generic XMP, Lightcraft, DxO
  PhotoLab, RawTherapee and ART, the context file of each folder, and on request the libraries of digiKam, darktable and Lightroom Classic, read only; Lightroom not checked on a real catalog yet) into a
  catalog that morfPhoto can read too.
- **The application** (Qt 6 Widgets, English and French) opens a catalog and offers filters, counts, a cross table
  drawn as a heat map (focal lengths real or in 35 mm equivalent), a focal length filter, contexts made from keywords (a tab of their own), a Gear tab that shows what each lens is used for (in which focal lengths and contexts, without advising; the more keywords are filled in, the more it means), a Focus points tab that shows where the camera aimed in the frame, the data quality report, the comparison of two groups and the list of the files kept, with their
  location one double-click away (from the bars of the profile too). It indexes folders in a band
  under every tab (a bar for the whole pass, one for the folder in hand), with an "Update the index" button for what is
  new and a "Reindex everything" button. It has menus with keyboard shortcuts, an illustrated help, a right-click "Add to
  Sillage" on folders and the new-version check. It calculates nothing itself.

**Embedding the engine?** Start with [docs/en/QUICKSTART.md](docs/en/QUICKSTART.md) and its examples.

See [docs/en/APP.md](docs/en/APP.md), [docs/en/API.md](docs/en/API.md), [docs/en/INDEXING.md](docs/en/INDEXING.md), [docs/en/INTEGRATION.md](docs/en/INTEGRATION.md) (a worked integration in a service) and the [glossary](docs/en/GLOSSARY.md).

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

The analysis engine is offered under two licenses, at the choice of whoever uses it: **GPL-3.0-only** or a
**commercial license**. The application (the window) is GPL-3.0-only only. Free software and free products owe nothing; software that is sold, once or
by subscription, takes the commercial license. The details are in [LICENSING.md](LICENSING.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Security reports: [SECURITY.md](SECURITY.md).
