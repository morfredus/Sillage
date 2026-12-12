# Sillage: to do

What is planned, in no fixed order. French version: [TODO.fr.md](TODO.fr.md).

## A search box in the filter panel

A category with many values is hard to go through. Under the name of a category, a search box where the start of a name is
typed narrows the list to the values that match. The values shown stay tickable, and a value that was ticked stays ticked,
and counted in the title, when the search hides it.

- Only for the categories that can hold many values: camera, lens and file type. Not for the ones with a few fixed values
  (lens kind, files of the shot, metadata source, edited, rating).
- Picked and rejected become one category named "Flag" ("Drapeau" in the French interface of Lightroom), with two
  boxes, "Picked" and "Rejected" ("Sélectionnée" and "Rejetée" in French), instead of two categories of two values each.

## Vocabulary of the cataloguers

The words of the program should be the ones photographers already know from Lightroom, darktable, digiKam, Capture One and
Photo Mechanic, not words of the engine: "Flag", "Rating", "Color label", "Keywords", "Edited", "File type", "Camera",
"Lens". An audit of every label (filters, charts, tables, the profile page, the help, the French translations) against
those programs, and a glossary in the docs that says which word stands for which field of the engine. Where the programs
disagree, the most common word wins; the French words follow the French interface of the same programs.

## Saved filters

A filter that can be saved under a name, changed, and applied in one click: "My cameras", "My lenses" and so on. The main
use is to analyse only the gear a person really owns, since a library also holds photos made with borrowed gear, which skews
the statistics of a practice.

- The engine already takes a `Filter`: a saved filter is a named, serialised `Filter` (JSON), so the window holds no logic and
  the command line and the integrations can use it too.
- Where to keep it is open: a "My cameras" filter belongs to the person, not to a catalog, but its values come from the catalog.
- A value that is no longer in the catalog (a camera that is gone) must be shown, never crash the page.
- In the window: a list at the top of the filter panel with save, rename and delete, and an entry in the View menu.
- A filter says which gear or theme is looked at; the period is a separate choice (the year boxes), so a filter may be
  saved together with a period, but the two stay two notions.

## Managing contexts

Contexts are shown today (the `context` dimension, read from the folder context files) but cannot be managed.

- A tab of their own to list, change and create them, with a few thumbnails of the photos to help choose the right one, as in
  PhotoHub.
- In the settings, the list of available contexts, which a person can create and change freely, with a hierarchy (parent and
  child).
- The engine learns the hierarchy: a filter on a parent includes its children.
- Two things stay apart: the definition of the contexts (name, parent, hierarchy) and the assignment of a context to a
  folder. Contexts get stable identifiers if the morfPhoto format allows it, so that renaming one reassigns nothing.
- Writing is handled with care: the program never changes photos or sidecars without being asked, and the folder context files
  keep the format of morfPhoto so that both programs read each other.
- Thumbnails are read-only and kept in a cache, never next to the photos; a RAW uses its embedded preview.

## The Profile tab

- Neutral, figured observations ("this zoom is mostly used at its two ends"), never a judgement on the person: a few that
  really tell something, not many anecdotal ones.
- A profile by period, and the comparison of two periods on the page.
- The subjects and the contexts on the page.
- The picture style tag of Canon is not checked yet.

## Fixes from a code review

A review of the engine and the providers found the code careful (every SQL query is parameterised, errors never report an
incomplete pass as complete, Windows quoting and long paths are handled, the C interface does not throw across its border) and
listed the points below. Points 3 and 4 were confirmed by reading the code; the others are to confirm before fixing.

1. **Silent write errors in SQLite** (the most important). In `indexer.cpp` and `catalog.cpp` almost no write result is
   checked: `begin()` in `refreshContexts` and before `markMissing`, `insertFile`, `updateFile` and `commit()`, and `error_`
   is never read. A full disk or a locked database ends the pass as "done" with data missing and no trace. Count the failed
   writes in the result of the pass (`IndexResult`, `RunCounts`) and log them.
2. **`addFolder` may return a wrong id.** After a failed `INSERT`, `sqlite3_last_insert_rowid()` still holds the row of the
   previous insert. Check the error before reading it, here and in `startRun` (and for the version id in the catalog).
3. **A file name with a newline can break the ExifTool stream on POSIX.** In `session.cpp` the arguments go one per line
   (`payload += a + "\n"`), so a file named `x\n-execute42\n` could desynchronise the `-stay_open` protocol. Refuse such
   paths, or escape them.
4. **`widen()` fails silently on Windows.** In `process_win.cpp`, if `MultiByteToWideChar` fails, `n` is 0 and the path
   becomes an empty string without an error. Same in `wide()` of `scanner.cpp`. Return an error or an optional.
5. **Photos of an unknown camera pass the camera filters.** In `select()` (`analysis.cpp`) `excludedCameras` and
   `ownedCameras` apply only to rows where the camera is known, so a photo without a camera passes "my cameras only". This
   contradicts the main use of the saved filters ("analyse only the gear a person owns"): decide it explicitly, and say it on
   the page.
6. **Known values outside the buckets are invisible.** `histogram()` counts a known value in `known` but, if it falls in no
   bucket, it shows nowhere in `rows`: "500 known photos" next to buckets that add up to 490. Add an explicit "out of range"
   bucket.

Minor:

- `ChildProcess::read` on Windows polls with `PeekNamedPipe` and `Sleep(2)`: simple, burns a little CPU during reads; a
  blocking thread or `CancelIoEx` would be cleaner.
- `probeAccessible` starts a detached thread per call, which stays blocked if a network drive never answers: a cap on the
  number of such threads would be prudent.
- `countFiles` lists every folder a second time before indexing (for an exact progress): on a NAS over Wi-Fi it doubles the
  cost; an option could skip it.
- `Stmt` is prepared again at every call: negligible on a desktop, to remember for an import of millions of rows.
- `medianOf` sorts a copy; `std::nth_element` would be linear (no visible effect here).

## Other

- The month names and the numbers follow the language of the system, not the one chosen in the program. Three things to tell
  apart: the language of the interface, the locale of the numbers and the locale of the dates and month names.
