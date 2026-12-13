# Sillage: to do

What is planned, in no fixed order. French version: [TODO.fr.md](TODO.fr.md).

## Vocabulary of the cataloguers

Started in 0.12.0-beta.1: the glossary ([docs/en/GLOSSARY.md](docs/en/GLOSSARY.md)) lists every label with what the darktable French
manual and the search results for Lightroom and digiKam say, and the six words where the programs disagree are settled. Left:
check the labels of the profile page and the charts against Capture One and Photo Mechanic, which were not checked, and say
"Boîtier" on the morfredus.fr pages.

The words of the program should be the ones photographers already know from Lightroom, darktable, digiKam, Capture One and
Photo Mechanic, not words of the engine: "Flag", "Rating", "Color label", "Keywords", "Edited", "File type", "Camera",
"Lens". An audit of every label (filters, charts, tables, the profile page, the help, the French translations) against
those programs, and a glossary in the docs that says which word stands for which field of the engine. Where the programs
disagree, the most common word wins; the French words follow the French interface of the same programs.

## Saved filters: what is left

Saved filters are in the panel and in the View menu, and a filter that names values the catalog lacks says so (0.12.0-beta.1).
Still to do:

- A way to keep a filter with its period on purpose (today the two year lists are part of the saved filter whenever they are set).
- "My cameras" has no option of its own and needs none: a filter on a category already removes the photos without a known value.
  If one day "my cameras" must serve something else than a filter (which cameras count in the Profile tab), the list belongs in
  the settings, filled by ticking cameras of the catalog.
- Where the filters live is settled for now (the settings of the program, one list for every catalog). Open: a way to share
  them between two computers.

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

- More neutral observations only if they really tell something (five are there since 0.12.0-beta.1: aperture, zoom ends,
  season, weekend, main camera), never a judgement on the person.
- Two periods are compared on the page since 0.12.0-beta.1. Still open: more changes between periods only if they really tell
  something (shutter speed, picture style, the files of the shot), and a period that is not whole years (a season, a trip).
- The picture style tag of Canon is not checked yet.

## Sidecars: collisions and the DxO edited state

A photo can have a `.xmp` and a `.dop` side by side, and they may disagree. Today the merge takes a field from the best
ranked provider that states it, and it has no notion of a conflict: the loser is silent.

- **Collisions between the `.xmp` and the `.dop`** are settled since 0.12.0-beta.1: the most recently written sidecar wins, or the
  one program the person trusts (Settings, Indexing). Open: count the disagreements and show them in the quality report instead of
  settling them without a trace; it needs the catalog to keep the information, so a change of format to weigh.
- **The edited state of a `.dop`** is read since 0.12.0-beta.1 (`Settings.Overrides` not empty), and a DxO rating of 0 no longer
  hides another sidecar's stars. What is left is the rule for a real disagreement (a rating of 4 in one, 2 in the other).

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

- Month names, weekdays and numbers now follow the language of the program (0.12.0-beta.1). Left: a separate choice of the
  number format for a person who wants English texts with French numbers, if anyone asks.
