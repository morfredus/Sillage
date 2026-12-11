# Contributing to Sillage

Thank you for your interest. ([Version française](CONTRIBUTING.fr.md))

## Before you start

- **Bug, idea or question?** Open an [issue](https://github.com/morfredus/sillage/issues) (bugs, feature requests, integrations, new metadata sources) or start a [discussion](https://github.com/morfredus/sillage/discussions) (questions, ideas).
- **Bigger change?** Talk about it first in an issue, so nobody works on something that will not be merged.
- Issues and pull requests can be written in English or in French.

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

## Making a change

1. Fork the repository and create a branch from the current development branch (`dev/X.Y.Z`, listed in the repository branches), or from `main` when none is open.
2. Keep the change focused: one subject per pull request.
3. Format the C++ files with `clang-format -i` (rules in `.clang-format`: 4 spaces, 100 columns; `.editorconfig` covers the other files). Comments are in English, and the build stays free of warnings (`-Wall -Wextra -Wshadow -Wpedantic`, `SILLAGE_WERROR=ON` in the CI).
4. Add or update a test when the engine changes: a case that fails without the fix is the best proof.
5. Run `ctest` before opening the pull request; the GitHub workflow builds on Linux and Windows too.
6. Add a line under `## [Unreleased]` in [CHANGELOG.md](CHANGELOG.md) (Added, Changed or Fixed). Version numbers are given by the maintainer: do not change `VERSION`.
7. Update the documentation in English and French when the behaviour changes. If you do not write French, say so in the pull request.

## Things to know

- **Line endings.** Every text file is LF (`.gitattributes`), except `.ps1` and `.bat` which stay CRLF. Files are UTF-8 without BOM.
- **Paths.** Paths are UTF-8 strings inside the engine and converted at the edges. Test with accented and unusual file names, on Windows too.
- **Sample data.** Never attach real library data or private metadata to an issue. Anonymise first.
