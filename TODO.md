# Sillage: to do

What is planned, in no fixed order. French version: [TODO.fr.md](TODO.fr.md).

## Goal: 1.0.0-rc.1

Decided on 2027-01-01: the inventory of what is missing (filters, ranges, data not handled) is dealt with **before** 1.0, in
three pieces of work, each published as a beta. Versions are the ones aimed at, with no dates. In order:

### 0.26.0-beta.2: read the new tags

First, so that this beta is the only one asking for a reindex (`kReadLevel`). The catalog keeps the raw tags: what shows them can
then come in any order. So the list must be complete before publishing, make by make, shutter count included (shown after 1.0).
Each make is to be checked on real files; what could not be is written down as a limit and does not block.

- [x] Flash.
- [x] White balance.
- [x] Metering mode.
- [x] Burst and drive mode.
- [x] Focus mode (AF-S, AF-C, manual).
- [x] Orientation (portrait, landscape) and aspect ratio.
- [x] Share of shots wide open for each lens (first check that the maximum aperture is available).

**In reserve, read at the same time**, with no display planned: enough to answer a remark quickly without asking for another
reindex.

- Exposure: maximum aperture, flash and its compensation, color temperature, exposure mode, scene type, light value, HDR and
  multiple exposure.
- Focus: subject distance, subject detection, Canon and Pentax AF modes and areas.
- Shooting: frame number in the burst, electronic or mechanical shutter, stabilisation, fractions of a second and time offset
  of the date.
- Image and gear: quality and compression, bit depth, color space, teleconverter, software, firmware.
- Place: GPS altitude and direction, country, region, city and location from IPTC and XMP (with the other library tags).

Rules: nothing more that is personal (owner name, contact details of the author); no bulky data (previews, curves, maker
tables). Before publishing, compare on the same library the indexing time and the catalog size with and without these tags
(reference at the bottom of the page); drop what weighs.

- [x] Detailed short focal lengths (a checkbox on Counts and Cross table).

**Measured on 2027-01-01**, read level 10, on 733 photos of about fifteen makes, Windows, idle machine:

| | Before (level 9) | After (level 10) |
|---|---|---|
| List entries (tag names) | 64 (60) | 144 (129) |
| Full indexing, mean of 3 | 25.3 s | 27.2 s (+7.5%) |
| ExifTool per photo (245 photos) | 24.2 ms | 26.7 ms |
| Catalog | 1.19 MB | 1.65 MB (+38%) |

The first version, which asked for the tags one by one, cost +40%. Every value already read is the same, except the ISO of one
Kodak DX6490: 80 (EXIF) instead of 79 (maker note). Not checked on real files: Pentax, Nikon Z, subject detection.

### 0.26.0-beta.3: positions and fixes (done)

- [x] Latitude and Longitude columns (decimal degrees) in the Files tab and its CSV export (asked on pixls.us).
- [x] ISO read from the maker note when the standard tag is absent; DxO sidecars with `[[ ]]` texts; "Unknown" and "0mm f/0" lens names.

### 0.27.0-beta.1: show the data

No reindex, free order, in several betas if needed.

- [ ] "Exact focal length" grouping (announced on the forum).
- [ ] End ranges: apertures below f/2 (f/1.2, f/1.4, f/1.8), ISO above 8000, exposures longer than 1 s, speeds faster than
      1/1000.
- [ ] Keyword filter in the panel.
- [ ] Hour and day of the week as groupings and filters (today only in the Profile).
- [ ] Free ranges in the filters for aperture, ISO and shutter speed (today focal length only).
- [ ] AF position map filtered by AF area mode, and the D7200 check.
- [ ] Flash, white balance, metering, burst, focus mode, orientation and ratio, wide open share: show them.
- [ ] Prime or zoom: read the lens name first ("70-200mm", "400mm"), with the focal lengths used as a fallback. A 400 mm with a
      1.4x teleconverter is told as a zoom today. No reindex (promised on pixls.us).
- [ ] A lens named only by its focal length and aperture ("200.0-500.0 mm f/5.6", exported JPEG) joins the full name seen on the
      same camera ("AF-S Nikkor 200-500mm f/5.6E ED VR"), only when there is a single candidate (promised on the ART forum).
- [ ] The 135-400 mm lens that does not exist (pixls.us): wait for the `exiftool -G1 -a -s "-*Lens*" -FocalLength` output asked
      for, and check the priority given to `LensID`.

### 0.28.0-beta.1: settle what 1.0 promises

- [ ] Lightroom Classic: finish the checks below, then "supported" or "experimental".
- [ ] Name of the "context" dimension (visible in the API).
- [ ] Period in saved filters (changes their file).
- [ ] Compatibility of the rule files, the filter files and the API. For the catalog the risk is low (numbered migrations,
      proven): upgraded automatically, at worst with a reindex; an older Sillage refuses a newer catalog.
- [ ] Vocabulary of the labels (Profile page and charts), help, documentation and screenshots up to date.

### 1.0.0-rc.1

Feature freeze, fixes only. Cameras with no test files do not block it: the limit is written down. The rest of this page
(thumbnails, context hierarchy, shutter count and so on) comes after 1.0.

## Lightroom Classic: checked on a real catalog

Checked on 2027-01-01 on a test catalog of 1,972 images (2025 and 2026): ratings 1 to 5, picked and rejected flags, green, blue,
purple and red labels, hierarchical keywords, virtual copy, plain and straightened crops. The yellow label was checked on another
catalog. Left: the "edited" state, not read.

## Next, from the forum (0.14.0-beta.4 and after)

In the order told to the forum, no dates:

1. **Make of the camera**: done in 0.14.0-beta.4 (Make category, Camera filter in two levels). The make reads in front of the model in
   the tables and charts since 0.15.0-beta.1.
2. **Duplicate lenses**: spelling differences (case, spaces, number format) are merged since 0.14.0-beta.4 (`lensKey`). Left: a
   lens named differently by the LensID and by the LensModel, or with the make in front. The example received from the ART forum (200-500 mm)
   gave the rule listed under 0.27.0-beta.1.
3. **Serial numbers** (body, lens) as an extra hint when present, never a mandatory key. They need the tags `SerialNumber` and
   `LensSerialNumber` read again. Done in 0.15.0-beta.1: the tags are read
   (read level 2) and two lens names that share a serial number are one lens. Left: the body serial is only kept (two bodies of
   the same model are not told apart).
4. **CSV export**: done in 0.14.0-beta.4 for the counts, the cross table, the data quality and the comparison, with the
   international or French format in the settings. The profile is a page, not a table: it has its own
   PDF report (same version). Left: the choice of the separator beyond those two formats, if someone asks.
5. **Shutter count**, with care: the value is frozen in the file at the time of the shot (MakerNotes, a field of each make, not
   written by every camera, and some count the mechanical shutter only). If it comes, it is shown as "read on the last known
   photo of each camera", only where it exists, never as the camera's own counter.
6. **Focal length after the crop** (asked on pixls.us, 2026-12-17): someone who crops a 70 mm shot wants it counted at the
   focal length it really frames, and still wants to see the real one. Not done: the engine reads the focal length and its 35 mm
   equivalent (crop factor of the *sensor*) from the EXIF, and the crop of a sidecar only serves the "edited" state.
   Test files: `01-Test-Sillage` (same shot, a raw DNG and its JPEG, cropped in six programs). Read on 2026-12-17:
   - **The idea**: an *effective* focal length = real focal length x the linear zoom of the crop, shown next to the real one (a
     switch "real / effective"), never instead of it. A photo with no known crop keeps its real focal length. The zoom is
     `1 / sqrt(share of the frame kept)`, where the share is width kept x height kept: it needs no image orientation, and it
     is the exact figure for a crop that keeps the ratio. For a crop that changes the ratio (3:2 to 1:1 or 16:9) the width, the
     diagonal and the area give different answers (the 1:1 crop of the ART raw: 1.26, 1.54 or 1.61): the area is the
     compromise proposed, to settle and to say in the help.
   - **ART (`.arp`)**: done by the test. `[Crop]` with `Enabled=true`, `X`, `Y`, `W`, `H` in pixels of the *processed* image, in
     the turned frame (a portrait shot has `W` up to 4000), plus `Ratio` (`1:1`, `16:9`...). It needs the full size: for the raw,
     ART's frame is 6012 x 4016 (its own `.arp` says so when the crop is off), not the 6112 x 4064 of `ImageWidth` nor the
     6000 x 4000 of `DefaultCropSize`: take `DefaultCropSize` and accept an error under 1%, or `ImageWidth` for a JPEG. A real
     `.pp3` also has `Enabled=true` with `W`/`H` equal to the full frame, and a disabled crop keeps numbers (`X=-1`): count a
     crop only when it keeps less than the frame.
   - **RawTherapee (`.pp3`)**: same keys as ART, not tested with a real crop in these files.
   - **darktable (`.xmp`)**: done by the test. `darktable:history`, operation `crop` (`modversion` 3), `params` = 24 hexadecimal
     bytes: four little-endian floats `cx`, `cy`, `cw`, `ch` (left, top, **right** and **bottom** edges as fractions of the image,
     not a width), then two integers (ratio). Seen: `0.062 0.076 0.871 0.896` for the raw, `0.328 0 0.892 1` for the JPEG. No
     image size needed. Rules: the history holds the crop **twice** in the raw (entries 11 and 12): the last enabled one before
     `history_end` wins; a crop with edges 0, 0, 1, 1 is none.
   - **DxO (`.dop`)**: done by the test. Under `Settings.Overrides`: `CropRect = { x, y, w, h }` (fractions, inferred and checked
     on the ratio: `0.319 0 0.665 1` with `CropRatio = 1` gives a square on a 6000 x 4000 frame; `0 0 0.861 1` with 1.294 gives
     1.29) and `CropAuto = false`. `Settings.Base` holds `0 0 1 1` with `CropAuto = true`: no crop. No image size needed.
   - **Lightcraft**: done by the test (`crop.geometry.rect`, `x0 y0 x1 y1`; the `.xmp` is written once its option is on).
   - **DigiKam**: done by the test (2026-12-17, read level 7). Not in the sidecar: its `.DNG.xmp` has no crop, the Image Editor crops
     **destructively** and saves a new file (`Crop DigiKam_v1.JPG`, 4452 x 3339, EXIF unchanged: still 18.3 mm). The crop is in the
     **embedded** XMP of that file, `digiKam:ImageHistory` (XML): a `digikam:RatioCrop` filter (`x`, `y`, `width`, `height` in pixels:
     682, 347, 4452, 3339) after a `digikam:RawConverter` one, and a `type="original"` entry that names the source file (with its
     absolute path, never kept). Read with `XMP-digiKam:ImageHistory`; the share is the last crop over the frame of the **original** (the
     history does not say it: ExifTool's frame of the original in the library), the crop of the saved file is given to the original,
     and the file is "derived" (left out of the profile, like a JPEG twin). Unknown when the original is not in the library, the crop does not
     fit its frame, or a resize or a free rotation comes before the crop. Not verified: other filters of digiKam that change the frame (only
     `Crop`/`RatioCrop` seen), and the exact size of the frame its raw conversion uses (6000 x 4000 assumed, from `DefaultCropSize`: a share
     3% off at worst against 6112 x 4064).
   - **Luminar**: no sidecar, the crop is in its own catalog: not readable, to say in the help.
   - The EXIF of every file also says `Crop: Off` (tag `XMP-grkit`, written by the camera): it is the camera's own crop mode,
     not the person's crop.
   - **Where**: a crop share per photo in the sidecar read (merged like the other fields: the latest sidecar wins), a column in
     the dataset, a second focal length series in the charts. The catalog format changes, so it goes with a version bump.
   Done on 2026-12-17: the readers of ART, RawTherapee, darktable, DxO and Lightcraft, the merge (a real crop wins over a "no crop"),
   `cropShare` and `cropZoom`, tested on values read from these files and run on the files themselves (the eight shares come out as
   expected). Also done, same day: the frame size (`DefaultCropSize`, else the EXIF size, else
   `ImageWidth`, read level 6; the frame of a DNG at 6000 x 4000 against ART's 6012 x 4016 gives a share 0.6% off). Done the same day: the column in the dataset, the catalog (schema 10, no longer shared with morfPhoto), the API, the profile page
   (the effective medians and the focal lengths by range, side by side with the real ones, only where a crop is known). Then the comparison table of the profile, the help page and the raw + JPEG pair (the RAW takes the crop of its
   JPEG twin). Left: a real / effective switch in the other charts (the dimension is there, the charts of the Counts and Matrix tabs can pick it), the rule for a
   crop that changes the ratio (area for now). Done after that: DigiKam (read level 7). Then ask the person on pixls.us for his own sidecars.

## AF position map (from the forum)

**Planned:** in the "Focus points" tab, clicking one or several AF area modes (bottom right table) updates the maps to the
selection; with nothing selected, every mode counts.

**To check:** the D7200 shows 30 shots with an AF position, although Nikon DSLRs are not placed (Live View shots? not checked).

The "Focus points" tab is done (branch `dev/0.26.0`). Left: try a Nikon Z and a Panasonic on real files, confirm the
off-center frames, place Nikon DSLRs (one table per body), Canon and Pentax. Tags:
[docs/en/AF_POINTS.md](docs/en/AF_POINTS.md).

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

## Contexts from keywords

Done since 0.13.0-beta.1: the `context` dimension follows ordered keyword rules (first match wins, one context per photo,
case and accents ignored, the folder context file or the rules first as a setting), the engine and every interface give the
same answer, the quality report counts what the rules leave out, and the screen **Settings, Contexts from keywords** edits the
rules (drop-down list of the catalog's keywords with search, sorted by frequency, an "only the keywords no rule lists" box, the
result of the engine shown as the rules change), now the Contexts tab of the settings window (in tabs by theme since
0.13.0-beta.1). The rules live in the user configuration, never next to the photos.

Still open:

- **Thumbnails to check a rule**: a few photos of the context it gives, read-only, kept in a cache and never next to the
  photos; a RAW uses its embedded preview.
- **Thumbnails in the Files tab** (suggested on pixls.us): a column of previews, loaded for the rows on screen only, from the
  same cache.
- **Name of the new dimension**: to decide, to avoid confusing it with the morfPhoto context (7 values) while both exist.
  Compatibility with morfPhoto still has to be validated; someone who uses Sillage is unlikely to use morfPhoto and
  morfAnalytics as well, so it is not a constraint on the design.
- **A hierarchy** (a parent context) only if the use justifies it: the rules file carries a version number for that.
- **Import and export of the rules** as a JSON file: done in 0.15.0-beta.1 (Import and Export buttons of the Contexts tab).
- Grouping `Street Photography` and `Street` stays the person's decision (a rule lists both); no automatic grouping.

## The Profile tab

- More neutral observations only if they really tell something (five are there since 0.12.0-beta.1: aperture, zoom ends,
  season, weekend, main camera), never a judgement on the person.
- Two periods are compared on the page since 0.12.0-beta.1. Still open: more changes between periods only if they really tell
  something (shutter speed, picture style, the files of the shot), and a period that is not whole years (a season, a trip).
- The picture style tag of Canon is not checked yet.

## Several practices in one library

A photographer may not have one practice but several that live together (a professional one and a personal one, say), and a
global profile averages them into one that fits neither. Contexts become a tool of the Profile tab, not a way to file photos.

- Done since 0.13.0-beta.1: the three levels. The `profile_by_context` operation gives the global profile, one profile per context
  and what sets each context apart from the rest of the shots (the focal length, aperture and ISO medians, the camera, lens and
  exposure mode used most, the share edited), and the Profile tab has the box **Compare the contexts** (a table, one column
  per context, and the changes under it). Left: the shutter speeds and the picture styles in the comparison, a context set
  against another chosen context and not only against the rest, and a page that tells the contexts apart without the table.
- The engine never decides that a context is "professional" or "personal" from keywords alone: the person writes the rules.
- Three cases are told apart, so that the figures do not look more precise than the data: photos explicitly given a context,
  photos with no identifiable context (no keyword, or none a rule lists), and photos whose context is ambiguous (keywords of
  more than one rule: counted by the quality report since 0.13.0-beta.1). A profile says how many photos it stands on and how
  many are left out.
- A possible discovery: a practice the person did not suspect (someone who thinks of themselves as a landscape photographer may
  find a large street practice in the data). Neutral observations only, as everywhere in the Profile tab.
- To explore before the architecture of the Profile tab is frozen.

## Sidecars: collisions and the DxO edited state

A photo can have a `.xmp` and a `.dop` side by side, and they may disagree. Today the merge takes a field from the best
ranked provider that states it, and it has no notion of a conflict: the loser is silent.

- **Collisions between the `.xmp` and the `.dop`** are settled since 0.12.0-beta.1: the most recently written sidecar wins, or the
  one program the person trusts (Settings, Indexing). Open: count the disagreements and show them in the quality report instead of
  settling them without a trace; it needs the catalog to keep the information, so a change of format to weigh.
- **The edited state of a `.dop`** is read since 0.12.0-beta.1 (`Settings.Overrides` not empty), and a DxO rating of 0 no longer
  hides another sidecar's stars. What is left is the rule for a real disagreement (a rating of 4 in one, 2 in the other).
- **The edited state of an ART `.arp`** is still unknown, and the test of 2026-12-13 says why. The ART forum (French) answered that a
  `.arp` exists as soon as the photo has been opened, so its presence says nothing. On one raw photo (ART 1.26.12), the file right
  after opening, after an exposure compensation of +1, and after putting it back to 0 compare as follows: opened to modified differs in
  20 keys, of which one is the change (`Exposure.Compensation`) and 19 are values ART computes itself once it has processed the image
  (the crop, the white balance, the chrominance denoising, the tone curve fitted to the histogram, the lens profile mode); modified
  to reset differs in exactly one key. So no flag, counter or version marks an edit, and a reset leaves no trace.
  Decision of 2026-12-13: "edited" stays unknown for ART. A rule "a setting the person adjusts differs from its default" would
  need a table of defaults per ART version and tests with many kinds of edits, and it would break with a person's own default
  profile, so it is not worth guessing. To reopen only if ART starts writing an explicit mark.
- **Developed and edited, two separate states** (decision of 2026-12-13, from an answer on the ART forum: an `.arp` exists as
  soon as the photo has been opened). *Developed* says that a sidecar of a developing program exists; *edited* says that the person
  changed settings. The first is read for everyone, the second only where the information exists (DxO, darktable, Lightcraft), and
  stays unknown for ART. In the profile, "how much of my library I develop" and "how much I edit" are two figures, never blended.
  - Done in 0.14.0-beta.1: `developedState` (sidecars) gives true for a `.dop` or an `.arp`,
    false when the sidecars read come from no developing program, unknown otherwise; the `developed` field of the dataset, the
    `developed` dimension, the `developed_rate` measure, the "Developed" line of the profile, the `developed` quality field.
    Nothing to index again: the value is derived from `library_sidecars` at load time.
  - **Not checked, so unknown**: the files of darktable, RawTherapee (`.pp3`) and Lightcraft. They count as "developed" only after
    checking when the sidecar is born (at opening, or after a first adjustment); until then a photo that has only those stays
    unknown, neither true nor false.
  - Left: the state in the context comparison and in the profile changes, and in the summary. The help, the glossary, the API
    and app pages and the CHANGELOG say it since 0.14.0-beta.1; the filters, the counts and the axes already offer it.
  - **A track for the ART "edited" state, set aside** (suggested on the ART forum on 2026-12-13): compare the `.arp` with the
    default profiles that ship with ART; an exact match means only opened, no match means edited. Not done, for three reasons.
    An `.arp` never equals a shipped profile as it is: ART computes about 19 keys itself from the image (crop, white balance,
    chrominance denoising, tone curve, lens profile mode), so the comparison would have to skip them, which is a list to keep.
    It needs the default profiles of every ART version, and a person's own default profile would be in none of them. And Sillage
    reads sidecars only: reading ART's configuration folder ties it to one computer and breaks on a library read from a NAS.
    A wrong "edited" is worse than an unknown one. To reopen only as an option, for the photos whose starting profile is known,
    with the count of photos it stands on shown.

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

## morfSystem integration: abandoned

Not planned and not to be restarted: Sillage's only network connection is the new-version check on GitHub, and that promise to
users is kept. The first step is kept for memory on the branch `dev/morf-integration` (see the CHANGELOG).

## Other

- Month names, weekdays and numbers now follow the language of the program (0.12.0-beta.1). Left: a separate choice of the
  number format for a person who wants English texts with French numbers, if anyone asks.
