# The catalog database

The engine can keep what it learns about a library in a SQLite database. The schema is morfPhoto's, version 8
(`PRAGMA user_version`), table for table and column for column: a base made by morfPhoto is read as it is, and
a base made here can be read by morfPhoto. Nothing has to be converted, and a second indexing of the library
is not needed when a morfPhoto base already exists.

## What it holds

`folders` (what is watched), `files` (one row per file: place, size, date, the shooting values as ExifTool
gave them, state present or gone), `index_runs` and `index_errors` (the history of passes and their failures),
`folder_contexts` (the context and subject of a directory), and the library: `library_files`,
`library_versions`, `library_keywords`, `library_sidecars` (one row per sidecar, readable or not). Values are
stored raw: 49, 50 and 51 mm stay 49, 50 and 51, and a RAW and its JPEG are two rows. An unknown value is NULL,
never zero.

## Opening

`Database::open` opens read-only (the file is never modified, even by a migration) or read-write, which
creates the file when it is missing. `migrate` applies each missing version in order, each in its own
transaction with the new number sealed inside it, so a failure leaves the base whole at the previous version. A
base that is newer than the program knows is refused rather than read wrongly.

## The dataset from a base

`loadDataset` turns the analysable photos of a base into an engine dataset: the photos that are present and not
in a folder left out of the analyses, in chronological order, unknown dates last. Reading goes through the same
query as morfPhoto's dataset export, so both give the same dataset.

- A NULL is **absent**, never a zero. A date that cannot be understood is **unusable**.
- Labels and keywords are known only when the sidecar of the photo's main version carries them: an empty list
  is a known "none", not an unknown.
- The position of the image's own EXIF wins; a sidecar's only fills a gap, and `gps_source` says which.
- The fingerprint (name in lowercase, size and shooting date, never the path) is FNV-1a 64 bits, the same as
  morfPhoto's, so datasets from several machines can be deduplicated. Lowercasing follows the simple Unicode
  mappings of the Latin, Greek and Cyrillic alphabets.
- A base older than version 8 loads without the library columns, and a warning says so.

## How it is checked

`test_sqlite` fills a base by hand (a folder left out, a gone file, an unusable date, a library with one
version, a sidecar position as a fallback) and checks each rule above. A manual check
(`tools/dataset-diff`) compares the dataset read from a real morfPhoto base with the dataset morfPhoto exported
as JSON from the same base: 26,203 photos, every cell of every column and its state, no difference.

SQLite is compiled with the project (`third_party/sqlite`, version 3.55.0, public domain), so nothing has to be
installed and every platform runs the same version. A host that already loads SQLite in the same process (morfPhoto,
through Qt) configures with `-DSILLAGE_SYSTEM_SQLITE=ON` to link the system copy instead: two copies in one process drop
each other's POSIX file locks when a connection closes, which breaks the locking of a base they share.
