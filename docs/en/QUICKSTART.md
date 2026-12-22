# Embed Sillage in your application

([Version française](../fr/QUICKSTART.md))

**Sillage - Photo Library Analysis** is an engine that analyses **information about photos**: when they were taken, with which camera and lens, at
which settings, with which keywords and ratings. You give it that information, you ask questions, you get figures. It
never needs the images, it has no window, no network and no Qt.

You do not need to know the Sillage application or any other program to follow this page. Every example below is a small
file of [`examples/`](../../examples), compiled and run by the tests.

**Licence first.** The engine is GPL-3.0-only, or a commercial licence for software that cannot follow the GPL
(a sold or subscription product owes a contribution). The policy is still a draft: read [LICENSING.md](../../LICENSING.md)
before building a product on it.

## Try it in five minutes

You need a C++17 compiler, CMake 3.22 or later and, to build the examples, Git.

```sh
git clone https://github.com/morfredus/Sillage.git
cd Sillage
cmake -S . -B build
cmake --build build
ctest --test-dir build -R example --output-on-failure
```

`ctest -V -R example_01` shows what an example prints.

## Put it in your own project

This is the whole `CMakeLists.txt` you need ([examples/host](../../examples/host) is the complete project):

```cmake
set(SILLAGE_BUILD_TESTS OFF CACHE BOOL "")
include(FetchContent)
FetchContent_Declare(sillage GIT_REPOSITORY https://github.com/morfredus/Sillage.git GIT_TAG v0.21.0-beta.1)
FetchContent_MakeAvailable(sillage)

target_link_libraries(my_app PRIVATE sillage::api)
```

| Link | When you want to |
|---|---|
| `sillage::api` | analyse photos you describe yourself (this pulls the core, nothing else) |
| `sillage::sqlite` | also read a catalog file made by Sillage |
| `sillage::index` | also let Sillage scan folders and read the photos (needs [ExifTool](https://exiftool.org)) |
| `sillage_c` | call the engine from C, or from any language that can call C |

If your process already uses SQLite, add `set(SILLAGE_SYSTEM_SQLITE ON CACHE BOOL "")`: two copies of SQLite in one
process break each other's file locks.

## Your first program

```cpp
#include <iostream>
#include "sillage/engine.h"

int main() {
    sillage::Engine engine;
    engine.loadDatasetJson(R"({"count": 3,
        "dictionaries": {"camera": ["Camera A", "Camera B"]},
        "columns": {"camera": [0, 0, 1], "iso": [100, 800, null]}})");

    for (const auto& row : engine.count({}, sillage::Dim::Camera).rows)
        std::cout << row.label << ": " << row.count << "\n";
}
```

The life of an `Engine` is always the same: create it, give it a dataset (`load` or `loadDatasetJson`), ask as many
questions as you like. Loading again replaces the dataset. There is nothing to close. One engine is not made to be
called from two threads at once: protect it with a mutex, or use one per thread.

## Pick your example

| I want to... | Example |
|---|---|
| see the shortest possible program | [01_hello.cpp](../../examples/01_hello.cpp) |
| hand over the metadata my program already has | [02_from_your_data.cpp](../../examples/02_from_your_data.cpp) |
| filter, draw histograms and cross tables | [03_filters_and_tables.cpp](../../examples/03_filters_and_tables.cpp) |
| describe someone's habits and how they changed | [04_profile.cpp](../../examples/04_profile.cpp) |
| relay JSON requests (web page, other process) | [05_json.cpp](../../examples/05_json.cpp) |
| turn keywords into contexts such as "Trips" | [06_contexts.cpp](../../examples/06_contexts.cpp) |
| read a catalog of the Sillage application | [07_read_catalog.cpp](../../examples/07_read_catalog.cpp) |
| let Sillage read a folder of photos | [08_index_folder.cpp](../../examples/08_index_folder.cpp) |
| call it from C | [09_c_api.c](../../examples/09_c_api.c) |
| call it from Python | [10_python.py](../../examples/10_python.py) |
| not compile anything in my language: start a process | [data/requests.jsonl](../../examples/data/requests.jsonl), below |

## Without C++: the command line

`sillage-cli` reads one JSON request per line and writes one answer per line. Any language that can start a process can
use it.

```sh
sillage-cli serve --stdio --dataset examples/data/photos.json < examples/data/requests.jsonl
```

```json
{"v":1,"id":"3","op":"histogram","dim":"aperture"}
{"v":1,"id":"7","op":"summary","query":{"filters":{"camera":["Fujifilm X100VI"],"year":{"from":2023,"to":2024}}}}
```

The requests file holds one example of most operations; [API.md](API.md) describes them all.

## Describing your photos in JSON

One array per field, one entry per photo, all of length `count`. Text fields hold the index of a word in
`dictionaries`. [data/photos.json](../../examples/data/photos.json) is a complete small file.

The usual columns are `taken_at` (`"2024-06-01 08:20:00"`, local time without time zone), `camera`, `make`, `lens`,
`focal_length`, `aperture`, `iso`, `shutter_speed_s` (seconds), `rating` and `keywords` (a list of indexes). All are
optional.

## Three rules that avoid surprises

An unknown value is `null`, never `0`. A statistic counts only the photos where the information is known, and tells you
how many that is (`known`, `total`): show that number next to your figure.

A filter on a field keeps only the photos whose value is known.

The engine returns figures and short keys, never sentences. The words shown to a reader are yours.

## Going further

[API.md](API.md) lists every operation and field, [INDEXING.md](INDEXING.md) explains how folders are read and
[INTEGRATION.md](INTEGRATION.md) tells how the engine was embedded in a real service. Formal JSON schemas are not
published yet; say so if you need them.

## Tell me how it went

If you try to integrate Sillage into your own project, I'd be particularly interested in your experience. You don't
need to commit to using it: even a failed integration attempt would provide valuable feedback. Write in the
[Discussions](https://github.com/morfredus/Sillage/discussions).
