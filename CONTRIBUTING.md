# Contributing to Sillage

Thank you for your interest. ([Version française](CONTRIBUTING.fr.md))

## Before you start

- **Bug, idea or question?** Open an [issue](https://github.com/morfredus/Sillage/issues) (bugs, feature requests, integrations, new metadata sources) or start a [discussion](https://github.com/morfredus/Sillage/discussions) (questions, ideas).
- **Bigger change?** Talk about it first in an issue, so nobody works on something that will not be merged.
- Issues and pull requests can be written in English or in French.

## Scope

Sillage analyses a photo library and reports figures. It is neither a viewer nor a photo editor. What is planned is in [TODO.md](TODO.md), with the version aimed at for each new feature: before starting one, say so in an issue. The current goal is 1.0.0-rc.1: from that version on, features are frozen and only fixes are merged.

## Contributor terms

Sillage is offered under two licenses (see [LICENSING.md](LICENSING.md)). Offering the second one requires the right to relicense every line, so **code and text contributions need a contributor agreement**. That agreement is not written yet. Until it is, please open an issue or a discussion and describe the change: bug reports, ideas, anonymised sample files and review comments are welcome without it.

## Get the code and build it

```bash
cmake --preset linux && cmake --build --preset linux      # or --preset mingw on Windows (MSYS2 UCRT64)
ctest --preset linux
```

## Rules that structure the project

- **The engine has no interface and no Qt.** Nothing outside `app/` includes a Qt header; the CI checks it.
- **No business logic in `app/`.** The application collects parameters, calls the engine and displays what it returns. No statistic is computed there.
- **One implementation per rule.** The C++, C, JSON and command-line interfaces call the same code. A rule written twice is a defect.
- **Photos and sidecars are never written** unless a feature says so explicitly and the user asks for it.
- **Missing data is not zero.** A value is known, absent or unusable, and statistics use only the first.
- **No network**, except the check for a new version on GitHub. This is a promise made to users.
- **The catalog format changes through a new numbered migration** (`providers/sqlite/src/schema.cpp`). An existing migration is never edited: an existing catalog must upgrade by itself.

## Making a change

1. Fork the repository and create a branch from the current development branch (`dev/X.Y.Z`, listed in the repository branches), or from `main` when none is open.
2. Keep the change focused: one subject per pull request.
3. Format the C++ files with `clang-format -i` (rules in `.clang-format`: 4 spaces, 100 columns; `.editorconfig` covers the other files). Comments are in English, and the build stays free of warnings (`-Wall -Wextra -Wshadow -Wpedantic`, `SILLAGE_WERROR=ON` in the CI).
4. Add or update a test when the engine changes: a case that fails without the fix is the best proof.
5. Run `ctest` before opening the pull request; the GitHub workflow builds on Linux and Windows too.
6. Add a line under `## [Unreleased]` in [CHANGELOG.md](CHANGELOG.md) (Added, Changed or Fixed). Version numbers are given by the maintainer: do not change `VERSION`.
7. Update the documentation in English and French when the behaviour changes. If you do not write French, say so in the pull request.

## Adding a piece of data, a grouping or a filter

The places to go through, following the flow:

1. **Reading**: the tag in `providers/exiftool/src/exiftool.cpp`, with an explicit group when the name means different things
   from one make to another (`Nikon:`, `Sony:`...). Asking for new tags means raising `kReadLevel`
   (`providers/sqlite/include/sillage/catalog.h`), which offers a reindex: batch them.
2. **Catalog**: `providers/sqlite` (a new migration if the schema changes, then `load_dataset.cpp`), and
   `providers/json-dataset` for the JSON input.
3. **Engine**: `core/include/sillage/dataset.h`, `analysis.h` and `core/src/analysis.cpp`. The default ranges are in
   `buildDefaultRanges`; the three views of the focal length (real, 35 mm equivalent, after crop) share the same edges.
4. **API**: `api/src/dispatch.cpp`. A published name does not change: scripts and saved filters depend on it.
5. **Application**: `app/src/Labels.cpp` (label, list of choices, `filterDims` for the panel: a grouping is not a filter by
   itself) and `app/src/FilterPanel.cpp`.
6. **Texts**: translation in `app/i18n/sillage_fr.ts`, help in `app/help` (both languages), `docs/en` and `docs/fr` (API,
   APP, GLOSSARY).

The words follow [the glossary](docs/en/GLOSSARY.md). What was only checked on some makes is written down as such.

## Things to know

- **Line endings.** Every text file is LF (`.gitattributes`), except `.ps1` and `.bat` which stay CRLF. Files are UTF-8 without BOM.
- **Paths.** Paths are UTF-8 strings inside the engine and converted at the edges. Test with accented and unusual file names, on Windows too.
- **Sample data.** Never attach real library data or private metadata to an issue. Anonymise first.

## Test files

Original files help read what each camera writes (AF positions in particular). Photograph something harmless (a wall, an object), with GPS off on the camera, and send the file as it came out of the camera: software that saves it again can lose the maker's data. The serial numbers of the camera and the lens stay in the file: be aware of it before publishing.
