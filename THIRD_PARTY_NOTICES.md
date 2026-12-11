# Third-party notices

Every dependency vendored under `third_party/` is listed here with its license and the reason it is
there. The engine core (`core/`) uses none of them.

## SQLite 3.55.0

- Folder: `third_party/sqlite/` (the amalgamation `sqlite3.c` and `sqlite3.h`, unmodified; origin and checksum in
  its `README.md`).
- License: public domain. <https://sqlite.org/copyright.html>
- Used by: `providers/sqlite` (the catalog database).
- Why vendored: a package then needs no SQLite installed, and every platform runs the same version. It is compiled
  without dynamic extension loading.

## nlohmann/json 3.12.0

- Folder: `third_party/nlohmann-json/` (headers, unmodified; license text in `LICENSE.MIT`).
- License: MIT. Copyright (c) 2013-2025 Niels Lohmann. <https://github.com/nlohmann/json>
- Used by: `providers/json-dataset` (reading the dataset), later the JSON interface of the API.
- Why vendored: a header-only JSON parser, so a build needs nothing installed. Why this one: it is
  the most widespread C++ choice and its license is compatible with both licenses of the project.
  The headers were copied from the MSYS2 package `mingw-w64-ucrt-x86_64-nlohmann-json`.
