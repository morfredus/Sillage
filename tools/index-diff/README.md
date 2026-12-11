# Indexing differential check

Compares what sillage's indexing pass writes with what morfPhoto's own pass wrote for the same photos. Nothing
from a library is stored here.

1. Take morfPhoto's dataset export of the library (`/api/v1/photos/dataset?with=library,gps`) as a JSON file.
2. Index a folder of the same library into a new catalog with `runindex`:
   `runindex <catalog.db> <root> <folder> <provider>...` (providers in order, best first).
3. `compare-subset <catalog.db> <dataset.json>` matches each photo by its fingerprint (name, size, shooting
   date) and compares every cell and its state: shooting values, sidecar fields, labels, keywords, position, context and subject.
   The folder id is left out: it belongs to each program's catalog, not to the photo.

Build `runindex` from `index/src`, `providers/*/src` (the process file of your system only) and the core
sources; `compare-subset` from the JSON import, the SQLite provider and the core. Link SQLite and, on Linux or
MinGW, `-pthread`. Do not put the `exiftool/src` folder on the include path: it holds a `process.h` that would hide
the system's. Manual check, not part of the build or the CI.
