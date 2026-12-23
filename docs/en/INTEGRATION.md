# A worked integration: Sillage inside morfPhoto and morfAnalytics

This page describes the first host that embeds the engine without the application: **morfPhoto**
(a long-running photo catalog service) indexes and answers through the engine, and **morfAnalytics**
(a statistics site) shows the answers. It serves as a reference for any host that wants the same.

**Sillage was designed to be embedded, and this integration proves it.** The engine has no Qt, no
network and no process of its own: a host links it as a library and gets indexing, filters and
statistics without rewriting a single rule. morfPhoto did it with about a hundred lines of glue
(`SillageIndex.cpp`), and the engine's own application, the command line and the host now give the
same figures because they run the same code.
Figures come from a real library of 26,253 photos on a Raspberry Pi with 8 GB of memory.

## The shape

```
PhotoHub (desktop client)  -- declares the folders to follow -->  morfPhoto (service, always on)
                                                                     |  engine linked in (static libraries)
                                                                     |  indexing loop + POST /api/v1/analysis
                                                                     v
                                                  morfAnalytics (page): sends filters, shows answers
```

- **The engine is not a service.** The host keeps its own process, port, status and restart policy.
  The engine is a set of static libraries linked into the host: no sub-process, no serialization of
  the catalog, one process.
- **The host owns the loop.** It decides which folders to follow and when to pass again; the engine
  runs one pass and returns. A cancelled pass keeps what it read and marks nothing as gone, so a
  restart resumes where it stopped.
- **The relay is a single route.** The host forwards the JSON request of the engine as it is
  (`POST /api/v1/analysis`) and returns the answer as it is. Nothing is re-interpreted on the way.
- **The page computes nothing.** It sends filters and draws what comes back.

## What exactly is embedded

| Part | In the host | Not in the host |
|---|---|---|
| Engine sources (`core`, `providers`, `index`, `api`, `third_party`) | vendored copy in the host tree (`third_party/sillage`), refreshed by a sync script | the Qt application (`app/`), the tests, the `sillage-cli` executable |
| Libraries linked | `sillage::index`, `sillage::api`, `sillage::sqlite` (and what they pull: core, scanner, ExifTool, sidecar, context and JSON providers) | none is a shared library or a service |
| Build | the host adds the engine directories as `EXCLUDE_FROM_ALL`: only what it links is compiled | the project's top-level `CMakeLists.txt` is not included, so the application and test options never apply |
| SQLite | the system copy (`SILLAGE_SYSTEM_SQLITE=ON`) | the amalgamation compiled with the project (9 MB, not copied) |
| Position-independent code | on, so the engine can end up in the host's library | |

The host code that talks to the engine is two small pieces:

- **the libraries of other programs** (optional): `digikamDb`, `darktableDb` and `lightroomCatalog` in the same options, each read
  only; see [INDEXING.md](INDEXING.md);
- **an indexing pass**: open the catalog read-write, `migrate()`, fill `IndexOptions` (roots, providers,
  ExifTool binary, `full`, `trigger`, and the `progress` and `cancelled` callbacks), call `runIndex`.
  A state `interrupted` is not an error: a vanished source or a requested stop leaves the base sound;
- **an analysis call**: open the catalog read-only, `loadDataset`, hand the dataset to an `Engine`,
  then `Engine::call(json)` returns the JSON answer. The dataset is reloaded only when the catalog
  revision changes, and one request at a time goes through the engine (a mutex in the host).

## Why a library and not a second service

- **No second port, no second status, no second restart policy** in a system where each service
  already owns those.
- **No copy of the catalog on the way**: the engine reads the host's own database file.
- **One failure domain**: if the host is up, the engine is up.
- **The promise of the application stays whole.** The Sillage application announces nothing and calls
  nobody but GitHub, for the version check. An integration that went through the network (announcing
  the application on the local network, reading a library through a gateway) was tried and abandoned
  for that reason. Embedding the engine does not touch that promise: the engine itself opens no
  connection, so any network exposure belongs to the host, which is already a network service.

## Keeping the copy in step

The host vendors the engine and takes it again with its sync script when the engine moves (a new
operation, a new filter). The version of the vendored copy is the content of its `VERSION` file, which the
host can show in its own status. Nothing links the two repositories at run time.

## What the host has to do

1. **Link the libraries.** Vendor the engine sources and build the `api`, `index` and SQLite provider
   libraries with the host. Linking the system SQLite (`SILLAGE_SYSTEM_SQLITE`) avoids two copies of
   SQLite in one process.
2. **Run the indexing pass from its own loop**, in a thread, with the cancellation and progress
   callbacks of the indexing options (see [INDEXING.md](INDEXING.md)). Publish the progress in the
   host status; the remaining time can be estimated from the counting phase.
3. **Forward the analysis requests** to the engine and reply with its answer.
4. **Tell the clients when a new pass is worth running**: the catalog stores the read level it was
   built with, and the host reports when it is lower than the one the engine now reads.

## Rules the two sides had to agree on

- A rating of 0 means **not rated**, never zero stars. A focal length, an aperture, a shutter speed or
  an ISO at 0 or below is **unusable**, never a measure. The page applies the same rules, so both
  calculations count the same photos.
- Names differ between producers ("Nikon D7200" in the host, "D7200" in the engine). The page maps one
  to the other by suffix and says so when a name has no match, instead of returning zero photos.
- The engine answers with figures and labels; the words shown to the reader belong to the page.

## What it cost, and what it gave

| Measure | Result |
|---|---|
| Full read of 296 photos (ExifTool and sidecars on a network mount) | engine 31 s, previous indexer 38 s |
| Pass with nothing changed, 2,045 photos | 4.6 s, previous indexer 2.8 s |
| Analysis call once the catalog is loaded | 2 to 40 ms (first call 2.6 s, to load) |
| Page data before | 4 MB and about 4 s per load |
| Page data now | about 5 KB, less than a second |

The first pass of the engine on a catalog written by another indexer re-reads the photos that have
sidecars, once (1 h 30 to 2 h for 26,000 photos). The following passes are incremental.

## How it was checked

Each operation was compared with the calculation it replaced, on the real library, before the old
code was set aside:

- about 3,500 matrix cells, group comparisons, the map at three cell sizes, 17 years of drift and the
  keyword table: no difference;
- the whole Exploration and Sort and edit pages, in both modes, with and without a filter: same text.
  The only differences are the count of distinct focal lengths (the engine rounds to a thousandth of a
  millimetre) and a prefix added when several machines are merged.

Two bugs found this way are worth remembering: a full pass was re-reading every sidecar of an
unchanged photo (fixed in the indexer), and a focal length of 0 mm was dragging the medians down in
the page (fixed by the "unusable" rule above).

## Keeping a way back

The previous calculation stays in the page as a fallback (several machines merged, an older host, an
engine that does not answer) and the previous indexer stays selectable in the host configuration. Back
up the catalog before the first pass: the engine migrates the database schema, in one direction only.

## What to reuse for another host

The operations used here are listed in [API.md](API.md): `histogram`, `matrix`, `summary`, `compare`,
`profile`, `quality`, `places`, `drift`, `timeline`, `overview`, `breakdown` and `top_focals`, all with the same
filters. A host that follows the four steps above gets the same pages and the same figures.

## Following an upgrade: from the engine to PhotoHub

An integration is also judged by what comes next. Here is how a feature born in Sillage reached the
screen of a client that does not link the engine: erasing the data of folders no longer followed, and
finding the unreadable files.

| Level | Version | What it brings |
|---|---|---|
| Sillage (engine) | 0.22.0-test.4 | `Catalog::deleteFolder`, `Catalog::purgeRemovedFolders`, the `unreadable` dimension |
| morfPhoto (host) | 0.31.0 | these functions behind its HTTP API |
| PhotoHub (client) | 0.27.0 | a "Dossiers" (folders) menu |

Both are deployed and working: morfPhoto on a Raspberry Pi 4, PhotoHub on Windows 11.

### In morfPhoto: refresh the copy, then plug in

1. **Take the engine again** with `scripts/sync-sillage` (`.sh` or `.ps1`). The copy goes from
   0.17.0-test.5 to 0.22.0-test.4; `cmake/sillage.cmake` and the linked libraries do not change.
2. **Replace the host's own deletion with the engine's.** morfPhoto had its own SQL to purge a folder.
   About ten lines (`eraseSillageFolders`) calling `deleteFolder` or `purgeRemovedFolders` take its
   place. The host gains the deletion of the contexts left orphaned and the compaction of the
   database. It only keeps the count of the photos, made beforehand.
3. **Open the API without breaking it.** `POST /api/v1/purge` accepts a new scope, `removed`.
   `GET /api/v1/folders?check_disk=1` adds the `gone` field, and `GET /api/v1/photos/unreadable` is a
   new route. An older client sees no difference.
4. **Let the read level do its job.** It goes to 8: an existing catalog is offered one full reading,
   once, to spot the unreadable files.

The host keeps what belongs to it: it refuses a purge while an indexing pass runs, and it probes the
disk with a bounded timeout. The rule "gone, as opposed to out of reach" (the parent folder answers
and is not empty) lives today in the window of the Sillage application, not in the engine: morfPhoto
wrote it again, and also skips the media declared removable.

### In PhotoHub: the API only

PhotoHub does not link the engine and does not touch the database. Its "Dossiers" menu gathers:

- **Purge unwatched folders**: it asks for the folders with `check_disk=1`, confirms the removed
  folders in one go, then the vanished folders one by one. No purge request leaves before the last
  answer, so "Cancel" leaves everything in place;
- **Unreadable files**: the server's list, turned into local paths by the mappings already in place,
  in the same window as the unreadable sidecars (now shared by both);
- **Removed folders**, where the data of a single folder can now be erased.

Facing an older morfPhoto, the list of unreadable files says it must be updated.

### What the example shows

The rule that erases is written once, in the engine. Each level adds what only it knows: morfPhoto the
state of its service and of its disks, PhotoHub the words and the confirmations. And the new feature
travels in a simple order: the engine, then the host, then the client.
