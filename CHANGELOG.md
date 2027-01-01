# Changelog

All notable changes to the project are recorded in this file.
The project follows [Semantic Versioning](https://semver.org/) (the `VERSION` file at the repository root).

## [Unreleased]

## [0.26.0-beta.3] - 2027-01-01

Positions in the Files tab, and four defects found on a library of 41,000 photos and on files sent from pixls.us.

### Added

- **Latitude and Longitude columns** in the Files tab and its CSV export, in decimal degrees with a point, ready for a GIS program.

### Fixed

- **ISO** is no longer missing on old Canon compacts, on a Nikon at an extended sensitivity and on files saved again by Nikon Editor: the maker note is read when the standard tag is absent. Photos already indexed get it after "Reindex everything", which is not required.
- **DxO PhotoLab sidecars** holding a text between double square brackets were refused whole, ratings and keywords included. "Update the index" reads the `.dop` files again.
- A lens ExifTool has no name for is listed as "5-16mm", no longer "Unknown 5-16mm".
- A lens with no electronics, written "0mm f/0" by Nikon bodies, is no longer listed as a lens of that name.
- The indexing screen no longer says the Lightroom Classic reading is not checked on a real catalog: it is, since 0.26.0-beta.2.

## [0.26.0-beta.2] - 2027-01-01

More metadata read, detailed short focal lengths, Lightroom crops.

### Added

- **Detailed short focal lengths**: a checkbox on the Counts and Cross table tabs splits "≤15 mm" into ≤7, 8-9, 10-11, 12-13 and 14-15 mm. Asked on pixls.us for Micro Four Thirds.

### Changed

- **More metadata is read** (read level 10): flash, white balance and color temperature, metering and exposure mode, maximum aperture, focus mode and distance, Canon and Pentax AF data, drive and burst, shutter type and count, stabilisation, fractions of a second and time offset, quality, firmware, GPS altitude and direction, and the place written in IPTC or XMP. Most is not shown yet: it is kept so that later versions need no new reread. Photos must be read again. ExifTool is now asked for every tag and the listed ones are picked, which keeps a full indexing within 7.5% of the former time (64 list entries before, 144 now).

### Fixed

- **Lightroom crops**: straightened crops are now read, and crops with an edge left in place are no longer unknown. An uncropped photo counts as not cropped.

## [0.26.0-beta.1] - 2027-01-01

Where in the frame the camera focused.

### Added

- A **Focus points** tab: where in the frame the camera placed its autofocus area, horizontal and vertical photos apart, with the cameras and the area modes (engine operation `af_map`). Positions are read for Sony, Fujifilm, Olympus and OM System, Panasonic and recent Nikon bodies; only Sony, Fujifilm and Olympus were tried on real files. Photos must be read again (read level 9). A box counts only the photos with a position.

### Changed

- Tab order: the tabs with the filters panel come first (Counts, Cross table, Profile, Gear, Focus points, Files, Data quality), Comparison and Contexts, without it, are last. The Ctrl+number shortcuts follow the new order.

## [0.25.0-beta.1] - 2026-12-31

Long focal lengths, asked on pixls.us.

### Added

- A **focal length filter** in the filter panel: from and to, in real millimetres or in 35 mm equivalent.
- **Focal length (35 mm equivalent)** as a grouping in the counts and the cross table (API: `focal_length_35`).

### Changed

- The default focal length buckets leave no gap and no upper end: from "≤15 mm" to "≥1000 mm". Figures by focal length range differ from the previous version. Before, they were narrow windows around usual focal lengths up to 310 mm, so that a 150, 280 or 400 mm shot fell "outside the ranges" and dropped out of the cross table.

### Fixed

- A chart could cut its widest label ("100-134 …") where fonts have fractional widths.

## [0.24.1-beta.1] - 2026-12-27

A GPS position of 0, 0 is no longer a place.

### Fixed

- A GPS position of 0, 0 (tags written with no fix) was read as a real place off Africa. The photo now has no position, and a sidecar's real one can fill the gap (#29). No new reading of the photos is needed.


## [0.24.1-test.1] - 2026-12-27

Local test build.

### Fixed

- A GPS position of 0, 0 (tags written with no fix) is no longer read as a real place off Africa: the photo has no position, and a sidecar's real one can fill the gap.

## [0.24.0-beta.1] - 2026-12-27

A look at what each lens is used for.

### Added

- A **Gear** tab (Ctrl+8): for each lens, its shots, the last month it was used, its focal lengths, the share of shots at the two ends of a zoom, the edited and rated shots, the crops, and the contexts it serves. It reports and does not advise: it is about lenses only, a camera body being a matter of feel, and the contexts are only as good as the keywords of the photos.
- In the engine, the operation `gear` (`Engine::gear`, `sillage-cli gear`).

## [0.23.0-beta.1] - 2026-12-27

Contexts in the main window, and filters that no longer lose shots.

### Added

- A **Contexts** tab, last in the main window (Ctrl+7): the same rules editor as in the settings, applied with **Apply**.

### Fixed

- A RAW now carries the keywords of its JPEG twin. When keywords were on the JPEGs only, a context made from them gave files but no shot, and the profile stayed empty.
- The profile lost the shots of which the filters kept only the JPEG of a RAW (file type, label...) or a copy saved by digiKam. That file now stands for the shot.

## [0.23.0-test.1] - 2026-12-27

Local test build.

### Added

- A **Contexts** tab, last in the main window (Ctrl+7): the same rules editor as in the settings, applied with **Apply**.

### Fixed

- A RAW now carries the keywords of its JPEG twin. When keywords were on the JPEGs only, a context made from them gave files but no shot, and the profile stayed empty.

## [0.22.0-beta.1] - 2026-12-23

First release of the 0.22.0 series; it gathers the local test builds below.

### Added

- Watched folders: **Delete data** erases from the catalog a folder and what was read from its photos; **Purge** does it for every folder no longer watched, then offers, one by one, the watched folders gone from the disk. In the engine: `Catalog::deleteFolder` and `Catalog::purgeRemovedFolders`.
- A filter for unreadable files (File state, Unreadable file). In the engine API it is the `unreadable` dimension.
- Integration guide: how this upgrade travelled into morfPhoto and PhotoHub.

### Fixed

- A file ExifTool could not read (empty, damaged, or not an image) was recorded as read. Catalogs indexed before are offered a new reading.

## [0.22.0-test.6] - 2026-12-23

### Changed

- Integration guide: morfPhoto and PhotoHub are deployed with the upgrade (Raspberry Pi 4, Windows 11).

## [0.22.0-test.5] - 2026-12-23

### Added

- Integration guide: how an engine upgrade (folder data deletion, unreadable files) travelled into morfPhoto and PhotoHub.

## [0.22.0-test.4] - 2026-12-23

### Changed

- **Purge** also offers the watched folders that have disappeared from the disk, with one confirmation per folder. A folder on a USB key, an external drive or a share that is not connected is not offered.

## [0.22.0-test.3] - 2026-12-23

### Changed

- The help screenshot of the watched folders shows the new buttons.

## [0.22.0-test.2] - 2026-12-23

### Added

- Watched folders: **Delete data** erases a folder and what was read from its photos from the catalog; **Purge unwatched** does it for every folder that is no longer watched. The photos on the disk are not touched. In the engine: `Catalog::deleteFolder` and `Catalog::purgeRemovedFolders`.

## [0.22.0-test.1] - 2026-12-23

### Added

- A filter for unreadable files (File state, Unreadable file): the Files tab lists them with their path. In the engine API it is the `unreadable` dimension.

### Fixed

- A file ExifTool could not read (empty, damaged, or not an image) was recorded as read. Catalogs indexed before are offered a new reading.

## [0.21.0-beta.1] - 2026-12-23

First release of the 0.21.0 series; it gathers the local test builds below. The application does the same as in 0.20.0-beta.1.

### Added

- A quick start and compiled examples for developers who want to embed the engine.

### Changed

- New logo and a descriptive signature, "Sillage - Photo Library Analysis", also in the help title and the quick start.

### Fixed

- On Windows, the C library no longer needs `libwinpthread-1.dll`.

## [0.21.0-test.5] - 2026-12-23

### Changed

- New logo, with the "Photo Library Analysis" caption (drawn as outlines, so it does not depend on an installed font). The icon is unchanged: the caption would not be readable at icon sizes.

## [0.21.0-test.4] - 2026-12-23

### Changed

- READMEs: the title now says what Sillage is ("Photo Library Analysis"), so the name is not found alone.

## [0.21.0-test.3] - 2026-12-22

### Fixed

- READMEs: the version badge showed 0.19.0-beta.1 and the CMake badge 3.21; they now show the published 0.20.0-beta.1 and the required 3.22, and say that `main` is ahead of the release.

## [0.21.0-test.2] - 2026-12-22

### Changed

- CI: ExifTool is installed in the engine job, so the tests that index files, among them examples 07 and 08, run on Linux instead of being skipped.

## [0.21.0-test.1] - 2026-12-22

### Added

- **A quick start for developers who want to embed the engine** (`docs/en/QUICKSTART.md`, `docs/fr/QUICKSTART.md`) and small examples in `examples/`: C++, C, Python, command line, and a complete host project. They are built and run by the tests.

### Fixed

- On Windows, the C library (`libsillage_c.dll`) still needed `libwinpthread-1.dll`, so a Python host could not load it.

## [0.20.0-beta.1] - 2026-12-22

### Added

- **A Files tab: where the photos kept by the filters are.** Name, folder, date, camera and lens of each file, sortable; a double-click opens the folder with the file selected, a right-click copies the path, and the list is exported as CSV like the other tables. The paths come from the catalog as it is: indexing is unchanged and nothing has to be read again.
- **From the profile to the files.** A click on any bar of the Profile page lists the shots that bar counts (a RAW and its JPEG are one, the RAW is listed).

### Changed

- The name column of the Files tab is wide enough for long camera file names.
- Comparison is now the last tab (Ctrl+6), after Files (Ctrl+5): it is the only one without the filters panel.
- **The help is completed and all its screenshots taken again, from a sample of a real library**: a Files topic, the list of the filter categories, what the figures of the profile say, subjects and contexts, and the gathered bars of the counts.

### Tested

- Automated tests on Windows, among them one that clicks every bar of the profile and compares the number of files with the bar. Opening a file location was tried by hand on Windows 11 and on Fedora KDE with the AppImage, not on macOS.

## [0.19.0-beta.1] - 2026-12-21

### Added

- **Who developed and who edited a photo.** The filters (and `developed_in` / `edited_in` in the API) name every program that developed (demosaiced) or edited a shot: "darktable", "dxo", "art"... or "None". A photo touched in two programs shows both. "Developed" and "edited" in the figures follow the order of trust of the other fields: the program chosen as main, else the one used last (the date of the sidecar), else the sidecars before the bases. A doubt counts as "None".
- darktable's library tells "developed": a raw darktable has opened in its darkroom (checked on a real library). digiKam and Lightroom Classic tell nothing yet: their tables are not verified on a real base, so they count as "None".
- **The libraries of darktable and Lightroom Classic as sources**, handled like digiKam's (`sillage-cli index --darktable library.db`, `--lightroom CATALOG.lrcat`, and a box each in the indexing window and the settings). Read only; the sidecars still come first. Read: ratings, rejections, color labels, keywords, positions, crops, and duplicates or virtual copies; "picked" for Lightroom, "edited" for darktable. darktable was checked on a library made by darktable 4.6.1. **Lightroom was not checked on a real catalog yet**: Adobe does not document it, the tables were taken from other programs that read catalogs. Both programs must be closed during the pass. See `docs/en/INDEXING.md`.

### Changed

- "Edited" no longer wins as soon as one sidecar says yes: it follows the order of trust, like the rating. Every program that says yes is still named.
- In the indexing window and the settings, the line of a library shows its file and its folders only once its box is ticked.

### Fixed

- Opening digiKam's base (`digikam4.db`) with "Open catalog" said "the database holds no catalog (schema version 0)". It now says it is a digiKam database, not a Sillage catalog, and where to use it: tick "Also read the library of digiKam" in the indexing window and choose the file there. Reported on r/digiKam.

### Tested

- Installation and operation checked by hand on Fedora KDE with the AppImage of 0.19.0-beta.1. Not tried: Lightroom Classic on a real catalog, darktable 5 libraries, the other packages of this build.

## [0.18.0-beta.1] - 2026-12-20

### Added

- **digiKam's own library as a source** (engine and `sillage-cli index --digikam FILE`): the ratings, pick and color labels, keywords (the tag tree, named people included) and positions that digiKam keeps in `digikam4.db` and writes into the files only on request. The base is opened read only and never modified. The sidecars still come first and digiKam fills what they do not state (`--prefer digikam` reverses it); a change made in digiKam is read again at the next pass. A collection digiKam wrote relative to its disk is found by trying the drives, or placed with `--digikam-root FROM=TO`; one that cannot be found is reported as a warning. Checked on a real base (DBVersion 17, 26,257 images): over an album whose XMP digiKam also wrote, both sources give the same library for 74 photos out of 74. See `docs/en/INDEXING.md`. In the application: the indexing window has a digiKam line, found from digiKam's own configuration (`digikamrc`, a SQLite base only) and unticked until the person ticks it (or chooses the base by hand); "Update the index" and the update at start-up use the same choice, and a collection that cannot be found is told in the strip. The settings can trust digiKam when it disagrees with a sidecar. The disk of a collection is found from the mount point its identifier names (network shares), then on the drives (Windows) or the mounted disks (`/mnt`, `/media`, `/run/media/<user>`, `/Volumes`: Linux and macOS, written for these systems and tried only on Windows so far). Not read: titles, captions, copyright, version history, MySQL bases.

### Changed

- A collection of digiKam that is not found by itself can be placed by hand in the application, in the indexing window and in the settings (one `FROM=TO` line per collection), as `--digikam-root` does on the command line.
- The settings carry the sources of the library in the Indexing tab: which sidecar readers are on, digiKam's library and which source counts. They are the same choices, kept in the same settings, as in the indexing window. The Sidecars tab is gone, its choice moved there.

## [0.17.0-beta.1] - 2026-12-20

### Added

- **A worked integration** (`docs/en/INTEGRATION.md`, `docs/fr/INTEGRATION.md`): how morfPhoto embeds the engine and morfAnalytics shows its answers, the rules agreed between both sides, the measured costs and how the result was checked. It also says exactly what is vendored and linked, what the host code has to do, and why a library rather than a service. The READMEs now say that embedding the engine is a purpose of the project.
- **`breakdown`**: one row per value of a dimension with the photos, the average rating and the shares edited and rejected, the figures of a "sort and edit" table; `overview` also counts the photos a sidecar or an XMP speaks of.
- **`filters.place`, `overview` and `top_focals`**: a query can keep only the photos of some squares of the position grid (the same squares `places` returns); `overview` gives the period covered, how many different cameras, lenses and focal lengths, and the shots with usable or incomplete settings; `top_focals` gives the focal lengths most used in whole millimetres. They are what a page still lacked to stop downloading the whole dataset for its first tiles, its map filter and its list of usual focal lengths.
- **`places`, `drift` and `timeline` operations**: the position grid of the photos (any step in degrees), the figures of each year (average rating, shares edited and rejected, the ten keywords that mark the years) and the cameras with the years they were used in. They were the last calculations a host still did by itself to draw its pages; with them, a host no longer needs the whole dataset to show a map, a chronology or a drift.
- **`matrix` accepts `rows_ranges` and `cols_ranges`**: a host that groups focal lengths its own way (morfAnalytics) gives its buckets for a numeric axis; without them the engine's buckets apply as before.
- **`SILLAGE_SYSTEM_SQLITE` option** (default off): links the system SQLite instead of the copy compiled with the project. morfPhoto embeds the engine as a library next to Qt, which loads the system SQLite in the same process; one copy only keeps the POSIX locks of the shared base intact. Used by morfPhoto 0.28.0 (indexing and analysis served from the engine).

### Changed

- **A full pass no longer reads again the sidecars that did not move.** It still reads every image again, but a photo whose size and date are unchanged and whose sidecars have the same digest keeps its library as it is. On the share of pi4fred, a full pass over 296 photos went from 49 s to 31 s (the former morfPhoto indexer: 37 s). A photo that really changed, or a changed sidecar, is read as before.
- **The help and its screenshots are up to date with 0.16.0**: the help describes the focal lengths used lens by lens and make by make, the
  focal length after the crop in the counts, the matrix and the comparison, and shows three new pictures (`profile-focal`, `profile-crops`,
  `profile-crops-chart`). All the screenshots of both languages were taken again, the About window with the version 0.16.0-beta.1.
- **The made-up catalog of the screenshots holds crops** (`tools/demo-catalog`), drawn apart from the other values so that the rest of the
  catalog is as it was, and `--help-shots` scrolls the profile to the focal and crop parts and gives the About window the height its text needs
  (the last lines of the French one were cut).

### Tested

- **Sillage runs on a Raspberry Pi 4**: tried there, everything works, and the indexing is faster than with morfPhoto.

### Fixed

- **The message after "Update in place" is no longer written to "tu"**: the French text told the person "ferme Sillage et lance-le". It now
  reads "fermer Sillage, puis lancer la nouvelle AppImage", like the other instructions of the program, its help and its documentation, which
  address nobody directly (a check of the French texts found no other case). The English text says which file to start ("start the new
  AppImage"). Found while trying the update in place with the real AppImageUpdate, which worked.

- **The test of the command line (`test_cli_index`) failed on Linux when ExifTool is installed**, and dumped core: it wrapped the command in one more
  pair of quotes, which only cmd.exe wants (any other shell answered "command not found"), it read the raw status of `system()` instead of the
  exit code, and it threw when the command wrote nothing. It runs on Linux now, and a failure shows as a failed check, not as an abort. Nothing
  changes in the program.

## [0.16.0-beta.1] - 2026-12-17

### Added

- **The crop of a development is read from the sidecars** (first step of the focal length after the crop, asked on pixls.us): ART and
  RawTherapee (`[Crop]`, in pixels), darktable (the last `crop` step of the history before `history_end`), DxO PhotoLab (`CropRect` of
  `Settings.Overrides`) and Lightcraft (`crop.geometry.rect`). Each gives the share of the frame it keeps; a switched-off crop is a known
  "no crop"; a real crop in one sidecar wins over a "no crop" in another. Checked on a shot cropped in the four programs (`ProviderRead.crop`,
  `cropShare`, `cropZoom`).
- **The focal length after the crop** is kept in the catalog and shown. Schema 10 (Sillage's own: it no longer follows morfPhoto) adds the crop
  to each version of the library; the dataset loads it (a crop in pixels is turned into a share with the frame of the image) and derives the
  focal lengths a shot really frames. The profile tells how many shots were cropped, the medians after the crop, and the real focal lengths by
  range with the crop counted, only where a sidecar tells a crop; the comparison and the matrices get the dimension "Focal length (after crop)"
  and two measures. A shot with no known crop keeps its real focal length. The API: `focal_length_effective`, `median_focal_length_effective`,
  `median_focal_length_35_effective`, `crop_known`, `cropped`. Sidecars are read again once (the library digest changed), to find the crops. The comparison table of the profile gets the 35 mm equivalent after the crop (only when a column has cropped shots), the help explains it ("Focal length after the crop"), and a RAW whose own sidecars say nothing about the crop takes the one of its JPEG twin.
- **Update in place for the AppImage** (Linux): when Sillage runs from an AppImage and `appimageupdatetool` (the command line of AppImageUpdate,
  or its AppImage) is on the machine, the new-version window gets an "Update in place" button next to the browser ones. The tool reads the
  update information embedded in the AppImage (`gh-releases-zsync`, latest release not marked "pre-release") and fetches only what changed; the
  new file is written next to the current one, and the program says how it went. Sillage does not speak zsync itself, nothing is downloaded
  without the tool, the file is not checked by Sillage, and without the tool the window is what it was. Tested with a script that stands for the
  tool (found in the folders given, run with the environment of the AppImage taken out, an exit code, a missing tool, a time-out); not tried
  with the real AppImageUpdate.
- **The crop made in digiKam is read** (read level 7). Its image editor never changes a file: it saves a new one ("name_v1.JPG") and
  writes what it did in its XMP, `digiKam:ImageHistory`, with the file it started from and the filters in order (`digikam:RatioCrop` and
  `digikam:Crop`: `x`, `y`, `width`, `height` in pixels). The crop is the original's: its share is that of the last crop over the frame
  of the original (its raw tags). The saved file is a copy of a shot already in the library, so its file kind is the new "derived" ("Copy saved
  by an editor") and the profile leaves it out like the JPEG twin of a RAW; a RAW takes the crop made on its JPEG twin. Nothing is guessed:
  an original that is not in the library, a crop that does not fit its frame, or a resize or a free rotation before the crop gives no share.
  The absolute path the history holds is never kept (only the name of the original). Checked on the shot of `01-Test-Sillage` cropped to
  4452 x 3339 in digiKam: the original takes a share of 0.62 and the shot is counted once.
- **The size of the frame is read** (read level 6) to turn the crop in pixels of ART and RawTherapee into a share: `DefaultCropSize` for
  a raw (6000 x 4000 where `ImageWidth` says 6112 x 4064 with the margins of the sensor), else `ExifImageWidth`/`ExifImageHeight`, else
  `ImageWidth`/`ImageHeight` (`ExifRecord.frameWidth`/`frameHeight`). Raising the read level makes the program offer to read the catalogs again.

- **The focal lengths really used, lens by lens and camera by camera**: the profile now says, for each of the eight lenses
  and cameras with most shots, the lowest, median and highest focal length it was used at, the whole millimetres most used
  and how its shots spread over the usual focal lengths, all in 24 x 36 equivalent. In the API: `focal_by_lens`, `focal_by_camera`.

- **A table of the focal lengths make by make**: for each make, which camera is used with which lens, and at which focal lengths
  (range, median, most used, 24 x 36 equivalent), so that a body that sits at 50 mm and another at 90 mm stand out. In the
  API: `focal_by_make`.

### Fixed

- **Check boxes in a dark system theme** (Flatpak, dark Linux themes) were dark on dark: the readable box of the dark theme is now also used when the system palette is dark. Search boxes get a visible edge and a lighter placeholder in the dark theme. The About window opens tall enough to show all its text, without a scroll bar.

- **The 35 mm focal length of Olympus raws**: an Olympus raw does not write it, so the "35 mm equivalent" figures (profile,
  focal lengths by lens and camera) counted only the JPEG twins. ExifTool's computed value (`FocalLength35efl`) is now used when
  the file has none and gives a crop factor (without one it only repeats the real focal length, which is no equivalent). This also
  fills the Fujifilm raws. The read level goes to 5, so a catalog read before is offered a full re-read the next time it is
  opened (Index, Reindex everything does it whenever you like).

- **Focal lengths Sillage computes or estimates are marked.** An asterisk (*) in the profile says that some shots of a lens, a
  camera or a make have a 35 mm equivalent the camera did not write: computed by ExifTool from the crop factor, or estimated by
  Sillage. Estimated: the focal length a manual prime declares (Panasonic with a 7Artisans lens, for instance), and the crop factor of a
  camera with interchangeable lenses seen on its other photos (at least 10 photos that agree, a factor up to 2.8: phones and compacts
  are never estimated). The Help explains the rules; the API gives `focal_computed`, `focal_estimated`.

- **The ISO of Kodak cameras**: Kodak writes the ISO in its own maker note, not in the usual place. It is now read there when the usual
  place is empty.

- **A 0 is no value**: a focal length, an f-number, a shutter speed or an ISO of 0 (what a body writes when a manual or adapted
  lens does not talk to it) was counted as a known 0 and pulled the medians down. It is now unusable, so it shows in the data
  quality and in no median.

## [0.15.0-beta.1] - 2026-12-16

### Added

- **The make in front of the camera**: wherever a camera is listed (counts, cross table, charts, the profile, the text of a
  filter), it reads with its make, "Nikon Z6", unless the model already starts with it ("Canon EOS R5"). In the Camera filter the
  make is the group, so the models under it stay plain. The key of the camera does not change: filters, exports of the engine and
  the API still use the model.

- **A lens and its lens ID are one lens.** A Nikon body writes a third-party lens under a model ("TAMRON AF 16-300mm F3.5-6.3 Di II
  VC PZD B016N") and ExifTool works out its name from its own list (the lens ID, "Tamron 16-300mm f/3.5-6.3 Di II VC PZD (B016)"):
  the two were counted as two lenses. When the lens ID of a photo is written differently from its model, both names are now one
  lens, shown under the most used. Nothing to re-read.

- **The cameras of a phone are one piece of equipment.** "Pixel 7 Pro back camera 6.81mm f/1.85", "Pixel 7 Pro back camera
  1.95mm f/2.2" and the front camera are listed as one lens named after the phone, "Pixel 7 Pro" (same for "Samsung Galaxy S8
  Rear Camera"). The most used lens of the profile is then a lens, not one of the three cameras of a phone.

- **The name shown for a lens that goes by several names** is, when there is one, the full name ExifTool gives (the lens ID), then
  the most used spelling: "AF-S DX Nikkor 35mm f/1.8G" instead of "35.0 mm f/1.8", the name a Nikon JPEG carries.

- **"----" is no lens.** Sony bodies write "----" as the lens when no lens talks to them (an adapted or manual lens): such a
  photo now has no lens stated, instead of a lens named "----". Nothing to re-read: the catalog is read as it is.

- **The time left during an indexing pass.** The band shows "(about 12 min left)" next to the count of photos, and while the
  sidecars are read. It comes from the pace of the last minute, not of the whole pass, so a folder already read does not make
  the next one look fast; nothing is shown in the first seconds, when the pace is not known.

- **Import and export of the context rules** as a JSON file (Settings, Contexts: Import... and Export...), to move them to
  another computer. Importing replaces the list being edited; it is kept only when the window is accepted.

- **The share developed among the changes between two periods** (the `profile_changes` operation and the Profile page): it is
  stated when it moved by five points or more, like the share edited, and apart from it (a photo can be developed and not touched).

- **Serial numbers, to tell one lens from another.** The body and lens serial numbers are now read (and kept with the other
  raw tags, so no new column and no schema change). Two lens names that share a lens serial number, like the lens ID written
  by one program and the model written by another, are counted as one lens, shown under the most used name. A placeholder serial
  ("0", "00000000", fewer than five characters) joins nothing. The cameras are not split by body: the serial of the body is only kept.
  The read level moves to 2, so a catalog read before is offered a new reading at the next launch: until it is read again, only
  the spellings meet, as before.

### Changed

- **Commercial license terms**: one-time fee tiers and a sliding royalty (see COMMERCIAL-LICENSE.md).
- **A progress at the end of an indexing pass**, while the sidecars are read.

### Documentation

- The help (English and French) tells the make in front of the camera, the lenses joined by name, lens ID, serial number and phone, the time left of an indexing pass, the import and export of the context rules and the share developed among the changes; every picture of the help was taken again.

## [0.14.0-beta.4] - 2026-12-15

### Added

- **The make of the camera.** A new grouping, **Make** ("Nikon", "Fujifilm"), in the counts and the cross table, and the
  **Camera** filter is now two levels: the make, then its cameras (ticking a make ticks its cameras). The camera stays the
  model, so no camera is counted twice. The make is read from what the files say, in a person's words ("NIKON CORPORATION"
  gives "Nikon"), and a photo that lost its make (an export) takes the one of the other photos of the same model. The cameras
  whose make no photo gives are together under "Unknown make", at the end. Nothing to re-read: the catalog already held the make.

- **The make in the profile**: the Equipment part lists the makes, models confused, with the years they were used in (next to
  the cameras and the lenses), and the two-column tables of the profile (two periods, contexts) have a "Most used make" line.
  The data of the profile in the interface of the engine has a new `makes` list.

- **The filters are in the order of their theme**: the camera, the lens (and prime or zoom), the shot (exposure mode, picture
  style), the files (type, files of the shot), the context and subject, the rating, flag and color label, then the work done
  (edited, developed, metadata source). Same filters, only the order changes.

- **A catalog read with fewer details is offered a new reading.** The catalog now remembers the set of tags its photos were
  read with (a "read level"; this version is level 1, so nothing is asked yet). When a later version reads more (serial
  numbers, say), a catalog read at a lower level gets one question at the next launch: read every photo again now, or not.
  The answer is kept, so the question is not asked at every launch; Index, Reindex everything stays available. The catalog
  moves to schema 9 (a small `meta` table); a first pass over an empty catalog, or a full pass over every folder, stamps it.

- **Export of the profile as a PDF report** (File, Export the profile as PDF, Ctrl+Shift+E, on the Profile tab): A4 pages with a
  title band (catalog, date, filters kept), each part of the profile with its charts and the line that says on how many shots
  it stands, and the page number at the foot. A title is never left alone at the foot of a page and a chart is never cut. The
  colours are those of a light page and the font a plain sans-serif, whatever the theme and the font of the window.

- **Export of the table as CSV** (File, Export the table as CSV, Ctrl+E): the counts (every value), the cross table, the
  data quality and the comparison; the profile is a page and is not exported. The numbers are numbers, blank where no photo
  has the information. A setting (Language and appearance, CSV export) chooses the format: international (comma, decimal
  point) or French (semicolon, decimal comma, UTF-8 with a byte order mark so that Excel reads the accents); without a choice
  it follows the language. A text that a spreadsheet would run as a formula ("=...", "@...") is written with a leading apostrophe.

### Fixed

- **One lens written in several ways was counted as several lenses.** Case, spaces and the way the numbers are written
  ("24-70mm" and "24.0-70.0 mm") no longer make two lenses; the spelling the most photos carry is the one shown. Two names that
  differ by a letter ("f/2.8G" and "f/2.8E") stay two lenses, as they are. A lens that the same model reports under two quite
  different names (an ID in one file, a model in another) is not merged yet: it needs a real example. Nothing to re-read.

### Documentation

- The help (English and French) tells the two-level Camera filter, the export as CSV and as a PDF report, the make in the profile
  and the order of the filters; a picture of the filter panel (the cameras under their make) is new, and every picture of the
  help was taken again.

## [0.14.0-beta.3] - 2026-12-15

### Added

- **The ExifTool program can be chosen in the settings** (Indexing tab) as well as in the indexing window; both keep the same choice.
- **The window no longer freezes while ExifTool is looked for.** The first start of the shipped ExifTool can take several seconds
  (Windows checks its files); the check now runs in the background and the window says "Looking for ExifTool...".

### Documentation

- The help (English and French) says that ExifTool is shipped in the Windows packages and where it is chosen, tells apart Developed and Edited,
  explains "Metadata source" and says that a camera is named without its make. A picture of the Indexing tab of the settings is new,
  and every other picture of the help was taken again (the window now shows the ExifTool check, and the Developed filter).

## [0.14.0-beta.2] - 2026-12-15

### Added

- **ExifTool ships in the Windows packages** (installer and portable zip, folder `exiftool`). The program looks for it next to
  itself before the PATH, so a first launch no longer stops on "ExifTool is not available". A program chosen in the indexing
  window still wins. Reported on the ART forum by a user of the portable zip.

### Fixed

- **One camera, one name.** "NIKON D700" (the RAW file) and "D700" (the same photo exported by another program) were two cameras
  in the filters and charts. A make from a short list (Nikon, Canon, Sony, Olympus, Fujifilm, Pentax, Panasonic, Leica...) is now
  taken off the front of the model when the catalog is read, so old catalogs are fixed without indexing again.

### Documentation

- The licensing pages and the READMEs say that the commercial license applies to the analysis engine, not to the application
  (the window), which is GPL-3.0-only only.

### Not done: the morfSystem integration (abandoned 2026-12-15)

Sillage promises its users that its **only network connection is the check for a new version on GitHub**, and nothing else. This
is written down so that people can trust the program with their photo library. An integration with the morfSystem ecosystem
(announcing the application on the local network through morfBeacon, then reading a morfPhoto library through a gateway) breaks
that promise, even when it is optional and local. The promise matters more than the feature, so the integration was stopped
after its first step and **never released**. Sillage stays a program that talks to nobody but GitHub, and only to ask for a version.

The first step was written and tested on the branch `dev/morf-integration` (a test build numbered 0.14.0-beta.2). That branch is
kept for memory only: it is not merged and not developed further.

This concerns the **application** only. The **engine** has no network code, and embedding it in a host
service (morfPhoto, since 2026-12-20, see `docs/en/INTEGRATION.md`) keeps the promise intact: the host is
the one that already listens on the network, the application still talks to nobody but GitHub.

## [0.14.0-beta.1] - 2026-12-14

### Added

- **Developed and edited are two separate states.** An ART `.arp` exists as soon as a photo has been opened (the ART forum
  confirmed it, and a test showed no key, counter or version marks an edit), so its presence says the photo was *developed*
  (demosaiced), not that the person *edited* it. Sillage now keeps both: **Developed** (new) says a sidecar of a program that
  develops raw files exists, **Edited** says the person changed settings and stays unknown for ART. A DxO `.dop` and an ART `.arp`
  make a photo developed. It is false when the sidecars read come from no developing program, and unknown when the photo has
  only darktable, RawTherapee or Lightcraft files or a sidecar that cannot be read: when those files appear is not checked yet,
  so nothing is claimed. Nothing to index again: the value is worked out at load time from the sidecars the index already holds.
  In the engine: the `developed` dimension and `developed_rate` measure (JSON, C++, command line), `developed` in the JSON
  dataset, the `developed` field of the quality report (`developedState` in the sidecars provider decides). In the window:
  "Developed" ("Dématricée") in the filters, the counts, the axes, the Profile tab (the table and the Development box) and the
  data quality page.
- **A tooltip on "Metadata source"** in the filter panel: it says which program's sidecar gave the metadata, that "darktable" is a
  `.xmp` darktable wrote, "xmp" any other `.xmp`, and "file" the XMP inside the image.

### Documentation

- Sidecars, glossary, API, app and help pages say what *developed* is and how it differs from *edited*. The TODO keeps the
  decision and sets aside the idea of comparing an `.arp` with ART's default profiles (ART computes about 19 keys itself, the
  profiles of every version would have to be kept, and a person's own default would be in none of them).

## [0.13.0-beta.1] - 2026-12-13

### Fixed

- **The help screenshots no longer show stretched letters.** They are taken on a platform with no screen, whose default
  "Sans Serif" resolved to a condensed face (Agency FB on Windows). The tool now names a common family (Segoe UI, Noto Sans,
  DejaVu Sans...), and every screenshot was taken again from the same made-up catalog.

### Added

- **Contexts from keywords, in the engine** (no window yet). The `context` dimension can follow the keywords the photos already
  carry, through ordered rules the host gives to the engine: "these keywords give this context", the first rule that matches
  wins, so a photo has one context and nothing is counted twice. Keywords are matched without regard to case, accents or
  spacing (`text::fold`), and their spelling is never changed. A setting says whether the keyword rules or the folder context
  file (`.morfphoto.json`) come first; the other fills the gaps. New operations `set_context_rules`, `context_rules` and
  `keyword_usage` (JSON, `Engine::setContextRules`, `Engine::keywordUsage`), `contextRulesToJson` and `contextRulesFromJson`
  for the host's configuration, and `--context-rules FILE` and `keyword-usage` on the command line. The rules stay in the
  engine across loads.
- **Profile by context**: the new `profile_by_context` operation (`Engine::profilesByContext`, `sillage-cli profile-by-context`) gives
  the profile of the whole selection and one per context, the three cases of a context kept apart (a context, none, one that
  could not be read), the files that match more than one keyword rule, and for each context what sets it apart from the rest of
  the shots, stated like the changes between two periods (both sides on at least 30 shots). The Profile tab has a second box,
  **Compare the contexts**: a table with one column for the whole selection and one per context, and the changes under it. The
  table of two periods and the one of the contexts are now one function. The engine never says what a context is.
- **The settings window is in tabs by theme**: Language and appearance, Indexing, Sidecars, Contexts, Updates, File manager.
  The keyword rules are the Contexts tab (`ContextRulesEditor`, a page of the window rather than a window of its own), and
  **Settings, Contexts from keywords** opens the settings on it. Cancel keeps nothing, OK keeps the rules that changed, and a
  context without a name is refused before anything is kept.
- **The rules editor**: rules in order (add, remove, up, down,
  rename), the keywords of each chosen in a drop-down list with a search box and a box "only the keywords no rule lists yet",
  most used first, each saying which other context already has it. What the engine answers for the draft is shown at once: the
  contexts and their photos, the photos with no context, with keywords no rule lists, and matching more than one rule. A choice
  says whether the rules or the folder context file come first. The rules are kept in the settings and read at every start.
  Help page, two screenshots and French translations included.
- **The quality report counts what the rules leave out**: `keyword_rules` gives the photos that carry keywords, how many have
  none that a rule lists (no error: they keep their keywords), and how many match more than one rule (the first rule decided).

## [0.12.0-beta.1] - 2026-12-13

### Added

- **When two sidecars of a photo disagree, the most recently written one wins** (it used to be the first provider in a fixed
  order). A rating of 4 in a `.dop` and 2 in a `.xmp`: the file written last holds the latest opinion. Sidecars written at the same
  time (darktable and Lightcraft share one `.xmp`), or with no known date, fall back to the order of the providers, and the image's
  own XMP stays last. **Settings, Indexing** can name one program to trust instead (a main cataloguer): its sidecar wins whenever it
  states the field. The command line has `--prefer NAME`. A new rule is applied at the next update of the index, which reads the
  sidecars again without opening the images. In the engine, `mergeReads` and `readLibrary` take the rule, and `IndexOptions` has
  `preferredSidecar`.
- **DxO PhotoLab: "edited" is read.** A `.dop` keeps the applied preset under `Settings.Base` and only what the person changed from
  that preset under `Settings.Overrides`, so a photo is edited when `Overrides` is not empty. On 10,418 real sidecars, 10,137
  have it empty and 281 hold real changes.
- **Lightcraft: "edited" is read.** The `.xmp` Lightcraft writes keeps every tool in `lc:settings` (a JSON document), all at their default
  value for a photo nobody touched, so the file alone said nothing. A photo is now edited when a tool the person sets is away from
  its default: light, color, curve, mixer, grading, effects, optics, crop, masks, spots. What the program fills in by itself
  (sharpening and color noise reduction per camera, the white balance read from the file, the lens profile) does not count, and a
  tool the reader does not know cannot make a photo look edited. Checked on 26,301 real sidecars: 18 had a tool moved by hand and
  the other 26,283 are untouched. The flag is still read, and the settings alone are enough to credit the provider.
- **ART sidecars (`.arp`).** ART, the RawTherapee fork, is a sidecar source of its own: its profile is the same INI as a `.pp3`,
  named `IMG.ARW.arp`, read from real ART 1.26 files. The color label and the trash flag come in; ART keeps no stars, and
  "edited" stays unknown (ART writes every tool as soon as an image is opened). The indexing window offers it, a list of sources
  saved before it existed gets it once, and unticking it afterwards sticks.
- **Update the index when the program starts** (Settings, Indexing; off by default). The same pass as the Update button runs in the
  background a second after the window opens, on the open catalog when it watches folders. Nothing opens and nothing is asked.
- **Two periods compared in the Profile tab** ("Compare two periods", a box at the top, off by default). Two year ranges A and B
  (the oldest year and the latest to start with) are shown side by side in a table, and under it the changes between them:
  a median focal length, aperture or ISO that differs, a camera, lens or exposure mode used most that changed, a share of
  edited shots that moved by five points or more, each only when both periods stand on at least 30 shots. The other filters
  of the panel apply to both. The engine has the operation `profile_changes` (JSON, and `Engine::profileChanges` in C++), the
  same on every interface.
- **"What the figures say" in the Profile tab**: up to five neutral observations (the aperture used most, how much of a zoom's
  shots sit at the two ends of its range, the three busiest months, the weekend share, the main camera), each with the number
  of shots it stands on and none on fewer than 30. The engine's `profile` returns them as `observations` (a kind and numbers),
  with the `contexts` and `subjects` of the folders, which have their own charts when the catalog holds any.
- **Saved filters in the View menu.** **View, Saved filters** lists the filters kept by name and applies the chosen one from any
  tab. The list is read when the menu opens, so a filter saved a moment ago is there.
- **A saved filter that names values the catalog lacks says so.** A camera that is gone, a year with no photo: a message names
  what is left out ("Camera: Canon EOS 40D", "Year: 1999"), and the rest of the filter is applied. Before, the values were
  dropped without a word.

### Changed

- **"Date taken" is now "Capture date"** (French "Date de capture"), the word darktable and Lightroom use.
- **Months, weekdays and numbers follow the language of the program**, not the one of the system: English on a French system
  reads "Aug" and "1,240", French on an English system "août" and "1 240". It changes with the language, without a restart.
- **French "Étiquette de couleur" is now "Label couleur"** (and "Labels couleur"), as photographers say it and as darktable
  writes it. The docs follow.

### Fixed

- **A DxO rating of 0 no longer hides the stars of another sidecar.** PhotoLab writes `Rating = 0` for a photo nobody rated (10,342
  of 10,418 real sidecars), and it was taken as a statement. It now says nothing, like RawTherapee's rank 0.
- **The same folder is the same folder on every interface.** The command line took a folder as it was typed (`C:\Photos\2024\`)
  and the program rewrote it first, so a catalog filled by both could watch one folder twice. The engine now does the rewriting
  (`normalizedPath`: forward slashes, no slash at the end, a network path kept whole, a relative path made whole, a Windows drive
  letter in capitals, a backslash kept as a letter on Linux), for the program, the command line and any program that uses the
  engine. The window compares and shows paths through that same spelling, and on Windows a folder is found whatever the case of
  its name.
- **"Unknown (47385)" is no longer shown as a picture style.** ExifTool prints that text for a code it cannot name (a Ricoh GR III
  writes one in the Pentax `ImageTone` tag); it was taken for a style and listed as one. It is now ignored, so the style is
  absent for those photos. The value is read from the raw tags kept in the catalog, so there is nothing to index again.
- **The categories opened in the filter panel stay open** after an indexing pass or a change of language. Before, the list was
  rebuilt closed.
- **A sidecar that changes is counted as an update.** The pass already read it again, but the strip said "0 updated" and the
  edit looked lost. It now counts the photo, and the docs say what "updated" means.

### Code

- **The share of known values in the data quality table comes from the engine.** The window computed it itself, against the rule
  that a window works nothing out: `quality` now returns `known_rate` for every field (JSON, C++ and command line).
- **The years on offer come from the engine** (`Engine::years()`), once, instead of being worked out twice in the filter panel and
  the Profile tab.
- **One SQLite statement class** for the catalog and the dataset read, instead of two copies; one `text::nonEmpty` for the
  ExifTool and sidecar readers; the command line cuts its lists with the shared `text::split`.

### Documentation

- **The glossary is checked against Capture One and Photo Mechanic Plus** (their own documentation, English interface): a table of
  what each says for the fields of the window. No word of the window changes; what stays open is listed.
- **A glossary of the words of the program** (`docs/en/GLOSSARY.md`, `docs/fr/GLOSSARY.md`): each label of the window, the field of
  the engine it stands for, what the cataloguers say (what was checked and what was not), and the words still open where the
  programs disagree.
- How "my cameras" works is written down (the window, the help, `docs/en|fr/APP.md` and `API.md`): a filter on a category keeps
  only the photos whose value is known, so ticking the cameras that are owned and saving the filter already leaves out the
  photos of borrowed cameras and those with no camera in their metadata. No option of its own is needed; `owned_cameras` and
  `drop_unknown_camera` stay for the results of morfAnalytics. The todo no longer lists that option.

## [0.11.0-beta.4] - 2026-12-13

### Added

- **Saved filters.** A list at the top of the filter panel keeps filters by name ("My cameras", "Borrowed cameras", "My cameras in
  2015 and 2018"), with **Save...**, **Rename...** and **Delete**. Choosing a name applies the filter. The names are the
  person's own, the list is the same for every catalog, and it lives in the settings of the program.
- **`filterToJson` and `filterFromJson`** in the engine API: a filter as the JSON `query` of the requests, read back with the
  same rules and errors as a request. The panel keeps its filters in that form, so a command line or an integration can use
  the same text.

### Changed

- **The Flag category always offers its two boxes**, Picked and Rejected (in French "Sélectionnée" and "Rejetée"), even when
  no photo of the catalog carries the flag yet. Before, a box showed only when a photo had the flag.
- **The year boxes are two lists** of the years the catalog holds, with "any" as the first line, instead of two number boxes
  where the word "any" was cut off. A saved year that the catalog does not hold gives "any".

## [0.11.0-beta.3] - 2026-12-13

### Added

- **A search box in the filter panel** for the three categories that can hold dozens of values: Camera, Lens and File type.
  Typing part of a name narrows the list, capitals do not matter, and the values left can be ticked as usual. A value ticked
  and then hidden by the search stays ticked and counted in the title of its category. The text survives a change of
  language, and Clear filters empties the boxes.
- **`drop_unknown_camera`** (engine `Filter::dropUnknownCamera`, JSON `drop_unknown_camera`): with `owned_cameras`, the photos
  without a known camera are removed too, so only photos of an owned camera stay. The default is unchanged (such photos
  are kept, as in morfAnalytics).
- **`outside`** in the counts of a histogram: the known values that fall in no bucket. The charts show them as a bar
  "Outside the ranges", so the buckets add up to the known count.
- **The state "incomplete"** for an indexing pass, and `writeFailures` in its result and in the JSON of `sillage-cli index`
  (`write_failures`). The strip says "Incomplete: N writes to the catalog failed".

### Changed

- **Picked and Rejected are one category, "Flag"** in the filter panel (French: "Drapeau"), with a box for each. The French
  word for Picked is now "Sélectionnée" (it was "Retenue"), as the cataloguers say it.
- **A reworked logo** (`assets/sillage-logo.svg`): the camera, the iris and the shutter ribbon, with the name drawn as vector
  paths, now on a light rounded card of its own, so it reads the same on a light or a dark page (the README shows it).

### Fixed

Found by a review of the code:

- **A catalog that refuses writes is no longer reported as done.** The writes of an indexing pass were not checked: with a
  full disk or a catalog locked by another program, the pass could end "done" with data missing and no trace. They are
  counted now; the pass ends "incomplete", logs the failure, and gives up after 25 of them. A pass that cannot be
  recorded ends "failed" and reads nothing.
- **A folder or a pass could get the id of another row.** After an `INSERT` that failed, the last row id is the one of an
  earlier insert: `addFolder`, the start of a pass and the keywords of a sidecar read it anyway. They check first.
- **A path that cannot be converted to UTF-16 no longer reaches Windows cut short.** `widen` (the ExifTool arguments) and
  `wide` (the folder walk) returned an empty string on a failure, which a folder or an argument took for a valid value;
  the walk now stops with an error and the process is not started.
- **The histograms said nothing about values outside their buckets**, so "500 photos known" could sit next to buckets
  adding up to 490. See `outside` above.

## [0.11.0-beta.2] - 2026-12-12

### Added

- **A font in the settings.** New group "Font": the family (each one written in its own face in the list, with "System font"
  first) and the size of the text of the whole program. A choice is applied to every window as soon as it is picked, with no
  restart, so the settings window is its own preview; Cancel gives the previous font back, "Default" goes back to the system
  font, and OK keeps it. A program left alone keeps following the system font.

### Fixed

- **The check boxes of the filter panel were invisible in the dark theme.** Fusion draws the edge of a box as the window colour
  made darker, which on a dark window is the colour of the box. The dark theme now draws its own check boxes, in the list and
  alone, with the colours of the palette (a clear edge, a blue box and a white mark when ticked, dimmed when disabled).

## [0.11.0-beta.1] - 2026-12-12

### Added

- **A Profile tab**: the practice of the photographer, drawn from the metadata of the selected photos, in one scrolling page:
  rhythm (shots by year, month, weekday and hour, days with a shot), technique (medians, the focal lengths used most and how
  concentrated they are, distributions of aperture, shutter speed, ISO and exposure compensation), habits (exposure mode, prime
  or zoom, RAW, JPEG or both, picture style camera by camera), equipment with the years it was used in, and development. The
  tabs are now Counts, Cross table, Profile, Data quality and Comparison (Ctrl+1 to Ctrl+5). The page describes a practice and
  never what a person is like.
- **A `profile` operation** in the engine, the same in C++ (`Engine::profile`), C, JSON and the command line
  (`sillage-cli profile`). A RAW and its JPEG count as one shot, every number comes with the photos it stands on, and a value
  nobody has is `null`. New dimensions: `exposure_program`, `picture_style`, `file_kind`, `lens_kind` (told by the engine from
  the focal lengths a lens was used at) and `exposure_compensation`; new measures: `median_focal_length_35` and
  `median_exposure_compensation`.
- **New shooting data**: ExifTool is now asked for the exposure mode and the picture style of each make (Fujifilm, Nikon, Sony,
  Panasonic, Olympus, Pentax and Ricoh). They are read from the raw tags kept in the catalog, so a catalog indexed with an
  older version must be indexed again in full ("Reindex everything") to fill them. The files of a shot (RAW, JPEG or both)
  are told when the catalog is loaded, from the names in each folder, with no new column: the catalog schema stays morfPhoto's.
- Help page and captures for the Profile tab, in English and French, and the demo catalog now has RAW and JPEG pairs, exposure
  modes and picture styles.

## [0.10.0-beta.5] - 2026-12-12

### Added

- The new-version window has a second button, "Download for this computer": it opens in the browser the file of the release
  made for this machine (installer or portable archive on Windows, .deb or AppImage on Linux, x86-64 or ARM64). The
  default button stays "See the release", the page that holds the notes, the checksums and the signatures. The program
  downloads nothing itself. The file is chosen from how the program was installed; when that cannot be told, only the
  page is offered. Engine: `sillage::chooseAsset` and the files of a release (`Release::assets`), tested on a real list.
- The texts of Qt's own windows (the folder chooser, Yes, No, Cancel, Save...) are in the language of the program: each
  package carries `qtbase_<code>.qm` for every language of the program, and a test checks that it is found and applied.
- A few file dialog texts that Qt's French lacks are translated in `sillage_fr.ts`.

- Settings, Appearance: follow the system (default), light or dark, the same on every platform and applied at once.
- The title bar shows the version next to the name, with the build for a beta or a release candidate ("Sillage
  0.10.0-beta.5 (build 1a2b3c4d)"); the About window always gives the build, and `sillage-cli --version` prints it. The
  build is the short hash of the commit, read when CMake configures (`sillage::build()`, `-DSILLAGE_BUILD=...`).

### Changed

- The new-version check is now on by default, and switched off in the settings. The statements that it is off by
  default (docs, help, About, README, the AppStream description) are corrected, and the Windows installer task is ticked
  as the program has it, an unticked task writing "off".
- The packaging scripts copy the Qt translations (Windows: `windeployqt --translations`, deb and AppImage: next to the
  program's data), and the CI installs the packages that hold them.

## [0.10.0-beta.4] - 2026-12-12

### Added

- A band at the bottom of the main window, under every tab, that shows the indexing: the whole pass and the folder in
  hand, each with its bar, the counter and the folder being read, a Stop button, and how the last pass ended. It owns
  the worker thread of the pass, so the tabs stay usable while it runs.
- Two buttons in that band, and in the new Index menu: "Update the index" (Ctrl+U) reads only what is new or changed in
  the watched folders, "Reindex everything" (Ctrl+Shift+U) reads every photo again after a confirmation. Both use the
  sources and the ExifTool program saved by the last window and open no window; with no watched folder yet they open the
  one that chooses the folders.
- An Index menu (update, reindex, add and index folders, watched folders) and a View menu: the four tabs by Ctrl+1 to
  Ctrl+4, the filters panel on and off (Ctrl+F, remembered, off on the comparison tab), Reset the filters (Ctrl+R).
  Entries that cannot act yet are greyed out (no catalog open, a pass in progress).
- "Menus and shortcuts" in the help, and a picture of the band with a pass in progress; the help text of the indexing
  section follows the new behaviour.
- `test_indexstrip`: the band (buttons, two bars from a progress report, a pass that cannot start, a pass over an empty
  folder) and the window that chooses (Start hands the request over, Cancel hands nothing); `test_mainwindow` checks the
  five menus, the greyed entries, the tabs by menu and the filters panel.

### Changed

- The indexing window no longer runs the pass: Start closes it and hands the request to the band, which shows the
  progress. Its "Read every photo again" box is gone, the "Reindex everything" button does that. The Close button is
  now Cancel. Watched folders moves from the Settings menu to the Index menu, which is where it belongs.
- A second pass cannot start while one runs, and closing the window during a pass stops it first, as before.

## [0.10.0-beta.3] - 2026-12-12

### Changed

- The README of both languages shows the logo and a screenshot of the window, gains a download section and a shorter,
  up to date status.
- The GitHub links of the README, CONTRIBUTING, SECURITY, the issue templates, the About window and the AppStream file
  use the name of the repository as GitHub writes it (`morfredus/Sillage`).
- The data quality texts are plainer. "Absent" and "unusable" become "missing" (no file, photo or sidecar, gives the
  information) and "unreadable" (a file has it, but it cannot be read or does not follow the format), in the quality
  table and its caption, the counts caption, the cross table caption, the help, the documentation and the README. The
  group lines read "N photos with every field known, M with none known". The engine and its JSON keep `absent` and
  `unusable`.
- Indexing progress: the pass lists every folder once before it reads anything, so the total of the whole pass is
  exact from the first photo on (before, with several new folders it was the photos listed so far and the bar went from
  0 to 100% at each folder). The indexing window shows two bars: the whole pass and the folder in hand, which starts
  again at each folder, with a "Counting the photos..." step first. `IndexProgress` gains the phase and the per-folder
  counts; the command line prints "counting the photos..." then the usual lines.
- The folder dialog of the indexing window takes several folders at once (Ctrl or Shift as in a file manager). It is Qt's
  own dialog on every platform, because the native ones take a single folder. The button reads "Add folders...".

### Added

- `test_folderpicker`: two folders selected in the dialog come back together.

## [0.10.0-beta.2] - 2026-12-12

### Changed

- The exit button at the top right of the window shows the icon alone (its tooltip names it).
- The year boxes of the filter panel no longer touch the edge of the window.
- The right-click entry in the settings is a box like the other options: ticked adds it, unticked removes it, both
  applied with OK. The "Remove it" button is gone, and the doubled label of the old button with it.
- The help screenshots are regenerated for these changes.

### Added

- The name is written "Sillage" (capital S) wherever a person reads it: window title, menus, About, help, README,
  documentation, installer, shortcuts, package descriptions and release texts, so that it stands apart from the word
  "sillage" in a sentence. Files, folders, the command (`sillage`, `sillage-cli`), package names and identifiers
  (`fr.morfredus.sillage`) stay in lower case. The Nautilus script is now "Add to Sillage"; the one written by
  0.10.0-beta.1 is still recognised and replaced, so no one keeps two entries.
- The size and the place of the main window are remembered and restored at the next start.
- In the help, a click on a screenshot opens it at full size in its own window, with a "Fit to window" box, so the
  screenshots are readable without making the help window larger.
- `test_preferences`: the right-click box writes, removes or leaves the entry, and a cancelled dialog touches nothing.

## [0.10.0-beta.1] - 2026-12-11

First public pre-release.

### Added

- Packages, built by the CI and attached to a release by the release script of the workspace: a Windows installer
  and a portable zip, a Debian package (amd64, and arm64 on a public repository) and an AppImage with its `.zsync`
  file for AppImageUpdate. The Linux packages and `SHA256SUMS.txt` carry a detached GPG signature (`.asc`).
- Windows packages bundle every library the program needs, found by following the dependencies of each program,
  library and plugin (Qt itself, but also harfbuzz, freetype, ICU, the MinGW runtime...). They were checked on a
  `PATH` without MSYS2. The installer is per-user by default and offers the right-click menu and the new-version
  check as optional tasks; uninstalling removes its registry keys and keeps the user's catalogs and settings.
- Linux installation rules (`cmake --install`): programs, desktop entry, AppStream description and icons, named
  after `fr.morfredus.sillage`. The CI validates the desktop file and the AppStream file, installs the `.deb` with
  `apt` and runs `sillage-cli --version` from it.
- `scripts/linux/package-deb.sh`, `scripts/linux/package-appimage.sh` (linuxdeploy and its Qt plugin, pinned by
  version and SHA-256), `scripts/windows/package-win.ps1` and `installer/sillage.iss`.
- `docs/en/PACKAGING.md` and `docs/fr/PACKAGING.md`: what each package holds, how to build it, how to verify a
  download (checksums and GPG signature).

## [0.9.0] - 2026-12-11

### Added

- Application menus, as in the other programs of the family: File (New catalog, Open, Open recent, Index photos,
  Show the catalog in its folder, Quit), Settings (Watched folders, Settings), Help (Help, Check for updates, About),
  and a Quit button at the top right of the menu bar.
- New catalog: asks for a name and a place and opens the indexing window; a name that exists is opened, never
  overwritten. Catalogs are proposed in a `catalog` folder next to the program when it can be written, otherwise in
  the personal data folder, or wherever the settings say. A catalog with no photo opens without trouble.
- Watched folders window: lists the folders of the catalog, stops watching one (its photos leave the analyses,
  nothing is erased) and watches it again. New in the catalog layer: `allFolders`, `removeFolder`, `restoreFolder`.
- Settings window: the language (moved out of its own menu), the place of the catalogs, the new-version check and
  the file manager entry.
- New-version check against the GitHub releases, off by default, once a day, with an option for betas and release
  candidates and a "check now" in the Help menu. The release choice and version comparison are in the engine
  (`sillage::updates`) and tested without a network.
- Right-click "Add to Sillage" on a folder (Windows registry for the current user, Nautilus script and Dolphin
  service menu on Linux), with a single running window that receives the folders (`sillage --add-folder PATH...`).
- Help (F1): one page per language with screenshots, made from a made-up catalog by `tools/demo-catalog` and the
  developer option `sillage CATALOG --help-shots DIR`. A test keeps the topics and the images complete in every page.
- Tests for the catalog location, the file manager entry (on a throwaway registry key or home), the update check (a
  local server), the single instance, the watched folders window, the main window and the help pages.

### Changed

- The application is split into a library of windows and a small `main`, so a test can build the real window.

## [0.8.0] - 2026-12-11

### Added

- RawTherapee sidecars (`IMG.ARW.pp3`): the stars (a `Rank` of 0 is "not ranked" and says nothing), the color
  label, the trash flag as a rejection, and the keywords of the metadata panel. New provider `rawtherapee`, with a
  box in the indexing window and in `sillage-cli index`; the folder walk keeps `.pp3` files as sidecars. Read from
  real RawTherapee 5.6 to 5.9 files.

### Changed

- SQLite 3.55.0 (public domain) is vendored in `third_party/sqlite` and compiled with the project, without dynamic
  extension loading. A build and a package no longer need SQLite installed, every platform runs the same version,
  and the executables carry no SQLite library. The checksum of the download is in `third_party/sqlite/README.md`.
  CI no longer installs `libsqlite3-dev` nor the MSYS2 SQLite package.

## [0.7.0] - 2026-12-11

### Added

- The application indexes from its window (File, Index photos, Ctrl+I): choose the catalog, add folders, pick the
  sidecar sources and the ExifTool program, then Start. The pass runs in its own thread with a bar and the count
  "X / N photos processed"; Stop ends it after the photo in hand, and the main window loads the catalog again when it
  ends. The pass is an `IndexJob` with no window of its own, tested apart (`test_indexjob`).
- `IndexOptions::cancelled`: a pass can be stopped between two files. It ends "interrupted", keeps what it read and
  marks nothing gone.

## [0.6.1] - 2026-12-11

### Added

- The application has its icon: the window, the taskbar and, on Windows, the executable itself (PNG files from 16 to 256 pixels embedded as resources, plus `app/resources/sillage.ico` and a resource script). The files are generated from `assets/sillage-icon.svg` (the 512-pixel PNG is kept for packaging).

### Changed

- The logo and the application icon are the hand-finished versions: the trail now starts at the center of the iris and flows in front of the lens. In the logo, the camera outline and the lettering take their color from a variable that follows the reader's color scheme (dark ink on a light background, light ink on a dark one).

## [0.6.0] - 2026-12-11

### Changed

- A rating of 0 now means "not rated": the dataset builder stores it as absent, so it no longer counts as a
  rating of zero in the average rating, the rating distribution, the rating filter or the data quality report
  (a catalog or an XMP file writes 0 for an unrated photo). This is the one deliberate difference from the Photo
  page of morfAnalytics, which counts it; the characterization oracle applies the same rule to the data it feeds the
  page, and `golden.json` is regenerated (only the rating figures move).

### Added

- `assets/sillage-logo.svg` (logo: camera, iris and trail, with the name drawn as vector paths, dark or light ink following the viewer's color scheme) and `assets/sillage-icon.svg` (application icon, 512 by 512).
- The application (`app/`, Qt 6 Widgets, built with `-DSILLAGE_BUILD_APP=ON` or the `mingw-app` and `linux-app` presets): a first window that opens a catalog written by `sillage-cli index` (or by morfPhoto), groups the photos by any dimension of the engine and shows the counts as a bar chart, with the number of known, absent and unusable photos below. It asks the engine and calculates nothing.
- Charts drawn with plain QPainter (`sillage_charts`), without Qt Charts: the layout of the bars is computed apart from the painting and tested, and the drawing is checked in an image without any window. Colours follow the palette, so a dark theme works.
- English and French interface. The source texts are English; each other language is one `app/i18n/sillage_<code>.ts` file embedded in the program, found by itself by the Language menu. The engine returns neutral keys and the window chooses the words, month names included.
- Filter panel: it lists, for each category (camera, lens, file type, context, subject, rating, rejected, picked, edited, metadata source, color label), the values the catalog really holds with their counts, and a range of years. What it gives back is an engine `Filter`, so the selection is the engine's. The checks are kept when the list is rebuilt, and the number of photos selected is shown in the status bar.
- Cross table tab: any two groupings crossed (the categories of the engine, or the buckets of focal length, aperture, ISO and shutter speed) with one measure in each cell (number of photos, medians, average rating, shares), drawn as a heat map in QPainter. A cell where no photo has the information is hatched, never drawn as zero, and the caption says how many photos were left out because a value was missing or unusable.
- Counts tab: the numeric dimensions (focal length, aperture, ISO, shutter speed) can be grouped too, with their buckets in natural order.
- The words a person reads (units such as `35 mm`, `f/2.8`, `1/250 s`, `42%`, month names, Yes and No) live in one place, `Labels`, and are tested without a window.
- Data quality tab: for every field of the engine's report, how many of the selected photos have it, lack it (absent) or carry a value that cannot be read (unusable, in red), with the known share, and for each group of fields how many photos are complete and how many have nothing known. It follows the filters of the left panel.
- Comparison tab: two groups of photos, each with its own conditions (the same panel as the filters, the left panel is hidden here), summarised side by side by the engine: number of photos, medians of focal length, aperture, ISO and shutter speed, average rating, shares of edited, rejected, picked and keyworded photos, and the most used focal lengths, lenses, keywords, metadata sources and color labels. A value that no photo of the group has reads "no data", never zero, and its tooltip says on how many photos it stands.
- CI: a Linux job builds and tests the application on Qt 6.4, and the Windows job builds it with the engine.

## [0.5.2] - 2026-12-11

### Changed

- Windows folder walk: it now uses the system's own listing (`FindFirstFileEx` with large fetches), which gives name, kind, size and date in one call. About 63,000 files of a real library take about 0.5 s instead of about 16 s, with exactly the same files, types, sizes and dates (compared with the previous walk, itself identical to morfPhoto's Qt scanner). Links and other reparse points still go through the standard library, so they are judged as before. Linux keeps the standard library's walk; both share the code that sorts a file into images and sidecars.

## [0.5.1] - 2026-12-11

Code cleanup and one speed fix; no change of behaviour.

### Changed

- The text helpers (`trim`, `lowerAscii`, `upperAscii`, `join`, `split`, number parsing, UTF-8 repair) now live in the core (`sillage/text.h`) and are shared by the providers. The context reader, the folder walk and the indexer no longer carry their own copies, and the context reader trims Unicode white space like the sidecar readers do.
- The indexing pass reads a file once through one helper instead of three copies of the same four lines; the comma and semicolon joins are one function.
- Section banners made of dashes are plain comments. The tests share one `tests/testfiles.h` (temporary folder, file read and write, test JPEG) instead of six copies of the same lines.

### Fixed

- Reading a sidecar or a context file allocated and cleared 16 MB each time, whatever the file's size; it now reads only what the file holds. A year of a real library (2,045 photos) is indexed in about 63 s instead of about 107 s, with the same dataset as morfPhoto's.

## [0.5.0] - 2026-12-11

Stage D: the engine indexes photo folders on its own.

### Added

- Indexing pass (`index/`, no Qt): `runIndex` walks the active folders, reads new or changed files with ExifTool (all of them in full mode), reads each photo's sidecars when their digest changed, and writes the catalog, with morfPhoto's rules step for step. A source that vanishes mid-pass leaves its folder as it is (nothing marked gone, pass "interrupted"); a failed read keeps the old values; a removable disk's files are never marked gone; writes go in batches closed around each slow read; the progress callback moves after each file read. The library digest is morfPhoto's own (SHA-1 of the providers and each sidecar's name, size and date). The context files (`.morfphoto.json`) are read too: see below.
- Catalog writes (`providers/sqlite`, `Catalog`): folders, files, runs and errors, the library, transactions; a base opened for writing has foreign keys on and the WAL journal, as morfPhoto's.
- Tests: `test_indexer` (a whole pass with a real ExifTool: first pass, idempotence, changed, vanished and returned files, full mode, unreachable source, chosen folders, roots, library off, ExifTool missing; SHA-1 vectors) and a manual differential check (`tools/index-diff`): a year of a real library indexed by Sillage gives the same dataset as morfPhoto's own export of the same photos, 1,237 photos, every cell and state identical.
- `docs/en|fr/INDEXING.md`.
- Folder walk (`providers/fs`, standard C++17, no Qt): `scanFolder` lists the images and the sidecar files (`.xmp`, `.dop` by default, configurable) of a watched folder with type, size and date, using morfPhoto's rules (23 RAW extensions plus JPEG, TIFF, HEIC, PNG and WebP; extension after the last dot, lowercase; a link to a file counts, a dead link does not). An interrupted walk (the source vanishes, or the file system fails) is reported incomplete with its reason, never as a short full list. Also `isWithinRoots` (`..` and links resolved, case-insensitive on Windows) and `probeAccessible` (a timeout around a possibly dead network mount). File dates are seconds since 1970 whatever the file system's clock.
- Tests: `test_scanner` (a built tree, the interruption, roots, reachability, links where they can be made) and a manual differential check (`tools/scan-diff`) against morfPhoto's own Qt scanner on a real library: 63,566 files and sidecars, the same set with the same types, sizes and dates. On Windows the walk is slower than Qt's (about 16 s against 1.4 s for 63,000 files), noted in `docs/en|fr/SCANNER.md`.
- Catalog database (`providers/sqlite`, system SQLite, no Qt): morfPhoto's schema, version 8, table for table (migrations 1 to 8, each in its own transaction with the version sealed inside, a newer base refused), opened read-only without ever modifying the file or read-write. `loadDataset` turns the analysable photos of a base into an engine dataset with morfPhoto's own query (NULL is absent, an unreadable date is unusable, labels and keywords known only when the main version's sidecar carries them, the image's position first then a sidecar's, folder labels), and the shot fingerprint (FNV-1a 64 bits, name lowercased with the simple Unicode mappings). A base older than 8 loads without the library, with a warning.
- Tests: `test_sqlite` (a base filled by hand) and a manual differential check (`tools/dataset-diff`) of the dataset read from a real morfPhoto base against morfPhoto's own JSON export of the same base: 26,203 photos, every cell and state, no difference.
- `docs/en|fr/DATABASE.md`. The CI installs the SQLite development files (apt on Linux, pacman on Windows).
- ExifTool provider (`providers/exiftool`, standard C++, no Qt, no process): the arguments to send (the same tag list as morfPhoto), guards for file names that would inject arguments or be read as options, the end-of-answer marker, reading of the JSON answer (date, make, model, lens, focal lengths, aperture, shutter speed readable and numeric, ISO, compensation, rating, position), the embedded XMP (`file` provider) read from the raw tags, and `applyExif` which fills the engine's fields with the three states (answered and present, answered and missing, could not be read or understood).
- Tests on invented answers (`test_exiftool`), and a manual differential check (`tools/exiftool-diff`) against morfPhoto's original Qt code on real ExifTool output: 8,033 images from seven makes, no difference (reading and embedded XMP).
- `ExifToolSession` (`sillage/exiftool_session.h`): runs ExifTool as one persistent process (`-stay_open`) and reads files one by one, with `probe` to check the binary at startup. The process is started with the operating system's own API (`posix_spawn` on Linux, `CreateProcess` on Windows): no Qt, and no change to the host's signal handling (a write to a dead process cannot raise SIGPIPE in the host). An answer ends at a numbered marker; without an answer in time, or when the process disappears, it is killed and a new one starts for the next file, so one bad file cannot shift the answers after it. Without `-stay_open`, or when the persistent process cannot start, each file gets its own process with the arguments sent on its input: on Windows ExifTool does not read a non-ASCII file name from the command line.
- Tests: `test_exiftool_session` (a real ExifTool on tiny JPEG files written by the test, both modes, accents, spaces and a marker lookalike in the names; skipped when ExifTool is not installed) and `test_exiftool_fake` (POSIX: a stand-in shell script that speaks the protocol, covering 50 files in a row, an error answer, a process that dies, a process that stops answering).
- `docs/en|fr/EXIFTOOL.md`.

- Folder context (`providers/context`, standard C++, no Qt): `parseContext` reads a `.morfphoto.json` with morfPhoto's contract (`morfphoto-context/2`) and rules: `schema` and `context` required, `subject` too from schema 2, text trimmed and upper-cased, a value outside the 7 contexts and 6 subjects kept and warned, a newer schema read as well as possible. The indexing pass reads a folder's file when it is new or its date changed, forgets it when gone, and logs an invalid file as a `context` error; `Catalog` writes the `folder_contexts` table. `fileModifiedTime` in `providers/fs`. Test `test_context`; `test_indexer` covers a changed, a removed and a broken context file. Checked against morfPhoto's export on a year of a real library that holds context files: 2,045 photos, every cell identical, context and subject included.
- `sillage-cli index CATALOG --root DIR [--folder DIR] [--provider NAME] [--full] [--exiftool FILE]`: one indexing pass into a catalog, counts printed as JSON. `--catalog FILE` on the analysis commands reads the photos straight from a catalog made by Sillage or morfPhoto. Test `test_cli_index`.
- Documentation: `INDEXING.md` and `API.md` (en, fr) cover the context file and the two commands.

### Fixed

- Tests: temporary folders were named with `std::rand()`, which repeats from one run to the next; they now use the clock. A test held a reference into a dataset whose owner was already gone, which crashed about one run in four on Windows.

### Documentation

- Architecture: new "Origin of the engine" section (en, fr): the sidecar and merge rules come from morfPhoto, the statistics from the Photo page of morfAnalytics; what is new in the engine.

## [0.4.0] - 2026-12-11

### Added

- Sidecar readers (`providers/sidecars`, standard C++, no Qt, no file access: the caller hands over the bytes): a bounded XMP reader (namespaces, entities, CDATA, ISO-8859-1 declared in the prolog; a truncated document keeps what was read), darktable and generic XMP (rating, rejected, color labels, hierarchical keywords, edited, position, title, rights), Lightcraft (`lc:flag`), DxO PhotoLab (`.dop` nested tables), matching of sidecars to images by name (`IMG.ARW.xmp`, `IMG.xmp`, darktable copies `IMG_02.ARW.xmp`, `IMG.ARW.dop`), and the field-by-field merge of providers with the same rules as morfPhoto (best ranked provider first; one "rejected" or "edited" wins).
- `applyLibrary`: fills the engine's library fields from a merged result. A field nobody states stays Absent, but becomes Unusable when one of the photo's sidecars could not be read, so the quality report tells "no sidecar says it" from "a sidecar says something we cannot read".
- Tests on invented sidecars (`test_sidecars`), and a manual differential check (`tools/sidecar-diff`) against morfPhoto's original Qt reader: on a real library of 26,547 images with 36,894 sidecars (darktable and generic XMP, Lightcraft, DxO), both give the same result for every image (sidecars found and readable, merged versions, sources, position). 37 sidecars are unreadable in both.
- `docs/en|fr/SIDECARS.md`: providers, merge rules, the three states, limits.

## [0.3.0] - 2026-12-11

Second milestone: the engine is checked against the page it replaces, and tells how complete the data is.

### Added

- Non-regression test against the Photo page of morfAnalytics (`test_characterization`): 28 filter scenarios, 63 cross tabulations (9 pairs of axes with 7 measures) and 4 group summaries, run through the engine and compared with the numbers the original page code gives on a synthetic dataset of 600 invented photos with missing values on purpose. Nothing real is stored, and the test needs no JavaScript.
- `tools/oracle/`: `make-synthetic.js` (the dataset, fixed seed) and `run-oracle.js` (runs the functions of the page, read from a morfAnalytics checkout and not copied, and writes `golden.json`). The page labels are translated to the neutral keys the engine returns.
- `docs/en/TESTING.md` and `docs/fr/TESTING.md`: how the comparison works and how to refresh the expected results.
- Data quality (`quality`): for any set of photos, how many have each field (`taken_at`, `camera`, `lens`, `focal_length`, `aperture`, `iso`, `shutter_speed_s`, `latitude`, `longitude`, `rating`, `rejected`, `edited_any`, `picked`, `keywords`, `color_labels`, `source`) as known, absent or unusable, and per group (shooting, place, development) how many photos have all its fields and how many have none. Typed (`quality`), JSON (`op: quality`) and command line (`sillage-cli quality`), identical through the three ways.
- Architecture note on sidecars: universal, one provider per format, merged field by field; first readers planned are those of morfPhoto (darktable, generic XMP, DxO PhotoLab, Lightcraft, embedded XMP), RawTherapee as first candidate.
- Architecture note on languages: the interface is bilingual (English, French) and open to more, the engine only returns neutral keys.

## [0.2.0] - 2026-12-11

First milestone: the engine without interface, fed by a dataset and reachable four ways.

### Added

- Engine data model (`core`): a value is Known, Absent or Unusable (`Value<T>`), and statistics will only use the first. Columnar `Dataset` (immutable snapshot, one state per row and column, dictionaries for text, lists for keywords and labels), `Photo` row and `DatasetBuilder` for hosts.
- Shooting time as wall-clock seconds with strict parsing (`parseLocalDateTime`): date or date and time, `-` or `:` separators, no time zone guessed, impossible dates refused.
- JSON dataset import (`providers/json-dataset`): reads the columnar form published by morfPhoto. Null is Absent; a wrong type, a code out of range or a malformed date is Unusable; a column of the wrong length refuses the whole document; skipped columns and folder entries are reported as warnings. Checked on a real library of 26 203 photos: no error, no unusable value, 132 ms.
- Vendored nlohmann/json 3.12.0 (MIT), listed in `THIRD_PARTY_NOTICES.md`.
- First calculations (`core/analysis.h`): `select` (a `Filter` with several choices per dimension as an OR and the dimensions together as an AND, numeric ranges, a year period, cameras left out of the practice or owned), `countBy` (one row per value, a photo with several keywords or labels counts once per value) and `histogram` (default buckets for focal length, aperture, ISO and shutter speed, or buckets given by the caller). Every result says how many photos lack the information and why (absent or unusable), so a percentage can say what it was computed on.
- Measures (`measure`): median focal length, aperture, ISO and shutter speed, average rating, and the edited, rejected, picked and keyword rates. Each comes with the number of photos that had the information, and with no value at all (never a 0) when none had.
- Cross tabulation (`crossTab`): two axes among the text and integer dimensions or numeric buckets, one measure per cell, rows and columns in a natural order (numeric for year, month and rating, bucket order for ranges). A photo whose value is missing on either axis is counted as unclassified instead of being dropped silently. Keyword and color label cannot be an axis.
- Group summary (`summarize`): the same figures for any set of photos (medians, rates, top three focal lengths, lenses, keywords, sources and labels), so two groups are compared with one way of counting.
- Public interface (`api/`): `sillage::Engine` with typed calls (count, histogram, matrix, summary) and one JSON dispatcher (`call`) with the operations `describe`, `load`, `count`, `histogram`, `matrix`, `summary` and `compare`. The JSON form is built on the typed form, not beside it. A misspelled filter is an error, never an empty filter; failures carry a code and never throw through the interface. Documented in `docs/en/API.md` and `docs/fr/API.md`.
- C interface (`sillage.h`, shared library `sillage_c`): `sillage_create`, `sillage_call`, `sillage_free_string`, `sillage_destroy`, with one function for every operation so the header never changes when an operation is added. No C++ runtime to ship next to it on Windows.
- Command line `sillage-cli`: `describe`, `count`, `histogram`, `matrix`, `summary`, `call` and `serve --stdio` (one JSON request per line). It is a client of the dispatcher like any other. On Windows its pipes are binary, so a message ends with a line feed and never a carriage return. About 0.2 s on a library of 26 203 photos, loading included.
- Tests: the typed and JSON forms agree, the C header compiles as C, and the same requests give identical answers through C++, the C interface and the command line.
- Year and month are derived from the shooting time when a photo is added, with its state.
- Checked against the Photo page of morfAnalytics on a real library of 26 203 photos: 17 filter scenarios (camera, period, rating, keyword, folder, type, context and subject, focal length, ISO, picked, edited, source, cameras left out or owned, month in a period), 323 comparisons of counts and histograms, 63 cross tabulations with their 7 measures and 4 group summaries, no difference.
- Tests: dates, dataset, calculations, and the import with a synthetic five-row dataset covering every state.

## [0.1.0] - 2026-12-11

### Added

- Repository skeleton: CMake project and presets (`linux`, `linux-arm64`, `mingw`), an empty C++17 engine library (`sillage_core`) that exposes only its version, and a smoke test.
- Continuous integration: engine built and tested without Qt (with a guard against Qt includes outside `app/`), Linux ARM64 on public repositories, Windows (MSYS2 UCRT64).
- Community files: contributing guide, security policy, code of conduct, issue forms (bug, feature, integration, new metadata source, question, documentation), pull request template, dependabot for the workflow actions. English and French.
- Licensing policy: GPL-3.0-only or a commercial license, described in `LICENSING.md` (draft).
