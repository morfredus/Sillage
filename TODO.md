# Sillage: to do

What is planned, in no fixed order. French version: [TODO.fr.md](TODO.fr.md).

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
- The engine has the option `drop_unknown_camera` for "my cameras only": a saved gear filter must set it, and the page says
  whether the photos without a known camera are kept.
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

## Left from a code review

A review of the engine and the providers found the code careful. Its main points (writes to the catalog that failed without
a trace, a stale row id after a failed insert, a path that fails to convert on Windows, known values outside the buckets,
photos without a camera passing "my cameras only") are fixed in 0.11.0-beta.3. A file name with a newline was already
refused before it reaches ExifTool (`exifPathProblem`). What is left:

- `ChildProcess::read` on Windows polls with `PeekNamedPipe` and `Sleep(2)`: simple, burns a little CPU during reads; a
  blocking thread or `CancelIoEx` would be cleaner.
- `probeAccessible` starts a detached thread per call, which stays blocked if a network drive never answers: a cap on the
  number of such threads would be prudent.
- `countFiles` lists every folder a second time before indexing (for an exact progress): on a NAS over Wi-Fi it doubles the
  cost; an option could skip it.
- `Stmt` is prepared again at every call: negligible on a desktop, to remember for an import of millions of rows.
- `medianOf` sorts a copy; `std::nth_element` would be linear (no visible effect here).

## Reference measurements

Sillage 0.11.0-beta.2 on a Lenovo Legion 5 (82JY, 17ACH6H): AMD Ryzen 7 5800H (8 cores, 16 threads), 32 GB of RAM, two NVMe
SSDs (WD Black SN750 SE 1 TB and SN770 2 TB), Windows 11. A baseline to compare the performance items with.

- The library: 1,203 folders, 62,930 files, of which 26,203 photos.
- Scan: 22 min 52 s.
- The photos are on the local C: drive of the Legion, read directly.
- The same library took about 7 h with morfPhoto on a Raspberry Pi 4: the indexation runs on the Pi and reads the photos of
  C: over the network, which adds to the slower hardware (so the two durations are not a like-for-like comparison of the
  programs).
- Reindexing is differential and almost immediate: under 1 min when a big folder is added.
- Opening Sillage and reading the catalog: immediate. The filters answer instantly.

## Other

- The month names and the numbers follow the language of the system, not the one chosen in the program. Three things to tell
  apart: the language of the interface, the locale of the numbers and the locale of the dates and month names.
