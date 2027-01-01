# The application

`app/` is a Qt 6 Widgets program, a client of the engine. It shows data and asks questions; every calculation is
the engine's. It is the only folder allowed to include Qt, and it is built only on request.

## Building

```
cmake --preset mingw-app      # Windows, MSYS2 UCRT64
cmake --preset linux-app      # Linux
cmake --build --preset <the same name>
```

Qt 6.4 or newer, with Widgets and the Linguist tools. The engine and its tests do not need any of it.

## Using it

Open a catalog with File, Open catalog (a file written by `sillage-cli index` or by morfPhoto), pick one from
File, Open recent, or give its path on the command line. The last catalog opens again at the next start.
File, New catalog asks for a name and a place and opens the window that chooses the folders, on the new file; a name that exists is
opened, never overwritten, so a catalog is only ever added to. Choose the dimension to group by; the chart
shows the twenty most frequent values and one bar for all the others. Under the chart, the caption gives how many
photos have the information, lack it, or carry a value that could not be read.

## Indexing from the window

Index, Add and index folders (Ctrl+I) opens the window that chooses what to read into a catalog, for the same pass as
`sillage-cli index`. It proposes the catalog in use (or any file, created when missing), lists the folders the
catalog already watches, lets more folders be added, and offers the sidecar sources (darktable, XMP, DxO PhotoLab,
Lightcraft, RawTherapee, ART), the libraries of digiKam, darktable and Lightroom Classic and the ExifTool program (the window says whether it is found).
The three libraries are shown the same way: darktable is looked for in its configuration folder (`library.db`), Lightroom Classic in `Pictures/Lightroom` (the `.lrcat` catalog written last). digiKam's line is found from digiKam's configuration (a SQLite base only) and left unticked until the person ticks it: the base
(`digikam4.db`) is then read, read only, as one more source (see [INDEXING.md](INDEXING.md)); the file can also be chosen by hand. It runs nothing itself:
Start closes it and hands the request to the band at the bottom of the main window.

That band sits under every tab, so a pass is always in sight whatever tab is shown. It runs the pass in its own
thread, so the tabs stay usable: the pass lists the folders first ("Counting the photos...") so that its total is
exact from the first photo on, then two bars move after each photo: the whole pass, with the count "X / N photos
processed", and the folder in progress, which starts again at each folder. Stop ends the pass after the photo in hand;
what was read is kept and nothing is marked gone. When the pass ends, the main window loads the catalog again and the
band gives the photos seen, new, updated, gone and in error. Closing the window during a pass stops it first. A second
pass cannot start while one runs.

Two buttons of the band (and the Index menu) run a pass over the folders the catalog already watches, with the
sidecar sources and the ExifTool program saved by the last window, without opening any:

- Update the index (Ctrl+U) reads only what is new or changed.
- Reindex everything (Ctrl+Shift+U) reads every photo again, after a confirmation.

A photo counts as "updated" when its file changed, or when one of its sidecars changed or the list of sidecar sources did:
the pass reads the sidecar again and says so, so an edit made in a development program is visible in the strip ("1 updated").
Settings, Indexing, "Update the index when the program starts" (off by default) runs the same pass in the background a
second after the window opens, on the open catalog when it has watched folders: nothing opens, nothing is asked, the strip
shows the progress, and the tabs stay usable. The same section chooses which sidecar counts when two of a photo disagree: the most
recently written one (the default), or one program trusted whenever it states the field (a main cataloguer; the library of one of the three programs can be that one). It applies at the
next update of the index.

With no catalog open, or no watched folder yet, both open the window that chooses the folders.

## Charts

Charts are QPainter code with no widget of their own to test. `layoutBars` decides where each bar goes, and
`paintBars` draws it on any painter, so a test draws into an image and reads its pixels. Colours come from the
palette of the window. Qt Charts is not used: it has no heat map, which the cross matrix needs, and a single
drawing layer keeps one look and one way to show missing values.

## Catalogs: where they live

A new catalog is proposed in a `catalog` folder next to the program when that folder can be written (a portable
install: the program and its data travel together), otherwise in the personal data folder of the system. The place
can be changed in the settings; "Default" goes back to following the program. The default catalog, `sillage.db`, is
the one a request from outside (see "Right-click menu") works on when none is open.

## Menus and settings

- **File**: New catalog (Ctrl+N), Open catalog (Ctrl+O), Open recent, Export the table as CSV (Ctrl+E), Export the profile as PDF (Ctrl+Shift+E), Show the catalog in its folder, Quit (Ctrl+Q). The
  same Quit sits as an icon button (no text, its tooltip names it) at the top right of the menu bar, in the style of
  the other programs of the family.
- **Index**: Update the index (Ctrl+U), Reindex everything (Ctrl+Shift+U), Add and index folders (Ctrl+I), Watched
  folders.
- **View**: the nine tabs (Ctrl+1 to Ctrl+9, the entry of the tab shown is ticked), Filters panel (Ctrl+F, remembered
  for the next start, off on the comparison tab, which has its own conditions, and on the Contexts tab), Reset the filters (Ctrl+R), Saved filters (the filters kept by name).
- **Settings**: Settings (Ctrl+,), and Contexts from keywords (the same window, opened on its Contexts tab; a catalog must be open).
- **Help**: Help (F1), Check for updates, About.

An entry that cannot act yet is greyed out: Watched folders, Show the catalog in its folder, Reset the filters and Saved
filters need a catalog open, and the Index entries wait for a pass in progress to end.

## The settings window

`PreferencesDialog` is a window in tabs by theme, in this order: Language and appearance (language, appearance, font),
Indexing (the place of new catalogs, the update of the index at start-up, the ExifTool program, and the sources of the library: the sidecar readers, the libraries of the other programs and which source counts, the same choices as in the indexing window), Contexts (the keyword
rules), Updates (the new-version check) and File manager (the right-click entry, hidden where it is not supported). Every
choice is a plain control kept with OK; Cancel keeps nothing and gives the previous font back.

## Focus points

The **Focus points** tab (`AfView`) draws the engine's `af_map` operation: one frame for horizontal photos, one for vertical
ones, then the cameras and the AF area modes. The window computes nothing. See [AF_POINTS.md](AF_POINTS.md).

## Gear

The **Gear** tab (`GearView`) lays out the engine's `gear` operation, one row per lens, under five fixed warnings: lenses
only, no advice, only what the photos show, a peak at a prime or at the end of a zoom is not a free choice, and the more
keywords are filled in the more the contexts mean. A bold line says on how many shots the contexts stand. It computes
nothing.

## Contexts from keywords

The **Contexts** tab of the settings (`ContextRulesEditor`) edits the keyword rules. It edits a `ContextRules` (see `API.md`)
and shows what the engine answers for it: no figure is worked out in the window. **Settings, Contexts from keywords** opens
the settings on that tab.

- The list on the left is the rules, in order (a photo gets the context of the first rule that one of its keywords
  matches). Add, Remove, Up and Down edit it; a double click renames a context.
- The keywords of the selected rule are chosen in a drop-down list (a pop-up window with a search box, a box "only the keywords
  no rule lists yet", and one box per keyword, most used first with the number of photos). It stays open while boxes are ticked and
  closes when the pointer goes elsewhere. The list comes from `Engine::keywordUsage`, and each row says which other context
  already has the keyword.
- The panel on the right shows the contexts found with their photos, the photos with no context, the photos with keywords no
  rule lists and the photos that match more than one rule: `count` on the context and the `keyword_rules` of `quality`. The
  dialog tries the draft rules on an engine of its own, so the open catalog is not touched until OK.
- A choice at the top sets which source comes first when a folder context file (`.morfphoto.json`) and the rules both give a
  context.
- OK of the settings window keeps the rules in the settings (the `contexts/rules` key, the JSON text of `contextRulesToJson`)
  when they changed, and the main window hands them to the engine, then the filters and every tab are shown again. A context
  without a name is refused before anything is kept. The rules are read at every start, so they apply to each catalog opened.

## New versions

On by default, and switched off in the settings: it is the only request the program makes, a plain GET that carries
nothing about the person or the photos. While on, it asks the GitHub
releases of the project once a day, a few seconds after starting, and says so only when a newer version exists,
with its release notes in the language of the program. Two buttons: "See the release" (the default, the page that holds
the notes, the checksums and the signatures) and "Download for this computer", which opens in the browser the file made
for this machine (installer or portable archive on Windows, .deb or AppImage on Linux, x86-64 or ARM64); the program
downloads nothing itself. The file is chosen from how the program was installed, and when that cannot be told (a build of
the person's own, an architecture with no such file) only the page is offered. A second box also announces
betas and release candidates. Help, Check for updates asks at once and always answers. The request is a plain GET
carrying the program's name and version, nothing about the person or the photos. The choice of the release and the
comparison of version numbers live in the engine (`sillage::updates`), tested without a network.

## Right-click menu

With the box ticked in the settings (unticked removes the entry, both applied with OK), a right-click on a folder offers "Add to Sillage". It runs
`sillage --add-folder PATH...`: when the program is already running, the request is handed to the open window (a
local socket, one window per person) and the second launch exits; the window comes forward and opens the indexing
window with the folders added to the list, ready to start. With no catalog open, the default one is created or
opened. On Windows the entry is written for the current user (`HKEY_CURRENT_USER\Software\Classes`) in the menu of
a folder and in that of a folder's background. On Linux a script for Nautilus and a service menu for Dolphin are
written in the user's own folders. Removing the entry removes exactly what was written.

## Help and screenshots

The help (F1) is one HTML page per language, `app/help/help_<code>.html`, embedded in the program, with the
screenshots of `app/help/img/<code>/`. A language without a page shows the English one. A click on a screenshot opens it at full size in a window of its own, so the help window stays small. The
screenshots are made
by the program itself from a made-up catalog, so nothing of a real library appears on them:

```
python tools/demo-catalog/make-demo-catalog.py demo.db --cli build/cli/sillage-cli
sillage demo.db --help-shots app/help/img
```

The made-up catalog holds crops too, so that the parts of the profile about the focal length after the crop have something to show. The second command is a developer tool: it opens the windows in each language, saves them and exits, using its own
settings so those of the person who runs it are untouched. A test checks that every topic exists in every page and
that every image a page points to exists, in that page's language.

## Languages

The source texts are English. A language is one file, `app/i18n/sillage_<code>.ts`, embedded in the program; the
language list of the settings shows the files it finds, each under its own name (the translation of "English" in the context
`Languages`). To add one, copy `sillage_fr.ts`, translate the entries and rebuild. The engine never returns a
sentence, only neutral keys (`true`, `8`, `xmp`), and the window turns them into words, so no translation can
change a result.

The language is saved with the other settings of the program and defaults to the system's. The month names, the weekdays and the
numbers (group separator, decimal mark, percent sign) follow the language of the program, not the one of the system, and change
with it without a restart: English on a French system reads "Aug" and "1,240".

The texts of Qt itself (the folder chooser, Yes, No, Cancel, Save...) use the translation Qt ships for the same
language, `qtbase_<code>.qm`. Each package carries it for every language of the program: next to the program on
Windows (`translations/qt_<code>.qm`, the same texts as `windeployqt` writes them), in `/usr/share/sillage/translations/` for the .deb and inside the AppImage. A language with no such
file still works, only those texts stay in English. A few texts of the file dialog that Qt's own French lacks are in
`sillage_fr.ts` (context `QFileDialog` and `QFileSystemModel`).

## Appearance and version

Settings, Appearance: follow the system (default), light or dark. The choice is applied at once and kept. It works the
same on every platform, with the Fusion style and a palette of the program's own; following the system gives back the
look the program started with. The charts draw with the palette, so they follow.

Settings, Font: a family (the list writes each one in its own face; only families that can show Latin text are listed)
and a size, applied to the whole program with `QApplication::setFont` as soon as one is picked, so every window, the charts
and the tables follow without a restart and the settings window itself is the preview. Cancel, or closing the window, gives
the font that was there before back; OK keeps it (`font/family` and `font/size` in the settings). The first entry, "System
font", and a size equal to the system's are stored as "no choice", so a person who never touches them keeps following the
system. In the dark theme the program draws check boxes itself (`DarkStyle` in `Theme.cpp`, a `QProxyStyle` over Fusion):
Fusion draws their edge as the window colour made darker, which on a dark window is the colour of the box and made the boxes of
the filter panel disappear.

The title bar shows the version next to the name: "Sillage 0.10.0" for a final version, and for a beta or a release
candidate also the build, "Sillage 0.10.0-beta.5 (build 1a2b3c4d)". The About window always gives the build. The build is
the short hash of the commit the program was built from, read when CMake configures (`-DSILLAGE_BUILD=...` sets it by
hand, and a build outside a git checkout says "unknown"); `sillage-cli --version` prints it too.

## Filters

The panel on the left lists, for each category, the values the catalog holds, with how many photos each has.
Checking values keeps the photos that have one of them in every category that has a check; the two year boxes
bound the years (each lists the years the catalog holds, and its first line, "any", means no limit). The panel does not select anything itself: it builds
an engine `Filter` and the window passes it to the engine, so the counts, the chart, the table and the number of
selected photos in the status bar all come from the same selection. Clearing the filters empties every check.

Three categories, Camera, Lens and File type, can hold dozens of values, so each starts with a search box: typing part of
a name (capitals do not matter) narrows the list, and the values that stay can be ticked as usual. A value ticked and then
hidden by the search stays ticked, and the title of the category still counts it. What was typed survives a change of
language, and Clear filters empties the boxes too. Picked and Rejected are one category, "Flag", with a box for each, as
the cataloguers show them. Both boxes are always there, even when no photo of the catalog carries the flag yet. "File state" holds one box, also always there,
"Unreadable file": the files ExifTool could not read at all (its `Error` tag, or a text under a photo's extension), which the catalog
keeps with `exif_ok = 0`. A warning alone (a truncated JPEG) does not count. The Files tab then gives their paths. The categories a person opened stay
open when the list is rebuilt, after an indexing pass for example.

The list at the top of the panel holds the filters a person keeps by name ("My cameras", "Borrowed cameras", "My cameras
in 2015 and 2018"). **Save...** stores the filter as it is now under a name (it asks before it replaces one of the same
name), choosing a name applies it, **Rename...** and **Delete** change the chosen one. A saved filter is the JSON of the
engine (`filterToJson` and `filterFromJson`, the same `query` as in [API](API.md)), kept in the settings of the program, so
it is the same for every catalog. A saved filter is also listed in **View, Saved filters**, which applies it from any tab.

A value that the open catalog does not hold (a camera that was sold and whose photos were removed, a year with no photo) is left
out when the filter is applied, and a message names it, so that the person knows the filter is not whole. The rest of the
filter is applied.

"My cameras" needs no option of its own: a filter on a category keeps only the photos whose value is known, so ticking the
cameras that are owned and saving the filter already leaves out the photos of borrowed cameras and the photos with no
camera in their metadata. When a camera is bought, tick it too and save again under the same name (Save... asks before it
replaces the old one).

## Files

The files the filters keep: name, folder, date, camera and lens, sortable by any column. Double-click (or Enter) opens the folder with the file selected (Explorer on Windows, Finder on macOS, the file manager over D-Bus on Linux, else the folder alone); a right-click copies the path. A file that is not there is said so, not opened. **Export the table as CSV** writes the list as shown.

A click on a bar of the profile opens the tab on the shots of that bar (a RAW and its JPEG are one, the RAW is listed), until the filters change or "Show all the filtered files" is pressed. Each bar carries a test of one row (`Bar::keeps`) that repeats the counting of the engine; `test_profileview` checks that every bar finds as many rows as it shows, so a change of counting in `analysis.cpp` must be told there too.

The engine holds no path: `loadDataset` hands the host one path per row of the dataset (`LoadResult::paths`), read from the catalog, so indexing is unchanged and no catalog needs to be read again.

## Cross table

Choose the rows, the columns and what each cell shows: the number of photos, the median of a focal length,
aperture, ISO or shutter speed, the average rating, or the share of edited, rejected, picked or keyworded photos.
Keywords and color labels cannot be an axis, because one photo may carry several. The colour of a cell follows its
value against the biggest of the table. A hatched cell means that no photo of it has the information, which is
not the same as zero; the caption gives how many photos could not be placed because an axis value was missing or
unreadable. Hovering a cell gives its photos. The map is QPainter code like the bar chart: `layoutHeat` places the
cells and `paintHeat` draws them on any painter, so a test checks both in an image.

## Profile

The practice of the photographer, in one scrolling page: rhythm (years, months, days of the week, hours, days with a
shot), technique (medians, most used focal lengths, how concentrated they are, distributions of aperture, shutter speed,
ISO and compensation), habits (exposure mode, prime or zoom, RAW, JPEG or both, picture style camera by camera),
equipment with the years it was used in, and development. Every number comes from the engine's `profile` operation
(`ProfileView` only lays it out as text and bar charts), and each distribution says on how many shots it stands. The page
never characterises the person: a short note says so, and the engine returns figures, not adjectives. "What the figures say"
lists up to five observations, each with the number of shots it stands on and none on fewer than 30: the aperture used most, the
share of a zoom's shots at the two ends of its range, the three busiest months in a row, the share of shots on weekends and the
main camera. They are the `observations` of the `profile` operation (a kind and numbers; the window writes the sentence).
The subjects and the contexts of the folders have their own charts when the catalog holds any.

"Compare two periods" (a box at the top, off by default) shows the page for two year ranges side by side: the lists hold the
years of the catalog, period A starts on the oldest year and period B on the latest, and the order the two years of a range
are picked in does not matter. A table puts the numbers that can sit next to each other (shots, medians, the most used
camera, lens and exposure mode, the shares edited and rejected, the average rating), and under it the changes the engine
states between them (the `profile_changes` operation): a median that differs, a most used item that changed, a share
edited or developed that moved by five points or more, each only when both periods stand on at least 30 shots. The other filters of the
panel (camera, lens, flag...) apply to both periods; the page below is still the profile of the panel's selection. The exposure mode,
the picture style and the compensation are read from the raw ExifTool tags kept in the catalog, so a catalog indexed with
an older version must be indexed again in full to fill them. The files of a shot (RAW, JPEG or both) are told when the
dataset is loaded, from the names in each folder.

"Compare the contexts" (a second box under the first, off by default, enabled when the catalog holds contexts) shows the
`profile_by_context` operation: first a sentence with the three cases (files with a context, with none, with one that could not
be read) and the files that match more than one keyword rule, then a table with one column for the whole selection and one
per context (the five with most shots; a note says how many are left out), and under it, for each context, the changes the
engine states against the rest of the shots. The window words the figures and decides nothing: it never says what a context is.

## Data quality

One row per field of the engine's report (capture date, camera, lens, focal length, aperture, ISO, shutter speed,
latitude, longitude, rating, rejected, edited, picked, developed, keywords, color labels, metadata source): how many selected
photos have the information, how many lack it and how many carry a value that cannot be read, with the known
share. Missing and unreadable are kept apart on purpose: a missing value is information no file gives (neither the
photo nor a sidecar), an unreadable one is there but its file cannot be read or does not follow the format, which is a
defect to look at (it is written in red). The engine names them `absent` and `unusable`. Under the table, each group
of fields (shooting, place, development) tells how many photos have every field known and how many have none known.
"Development" is the group of what a person did afterwards: rating, rejected, edited, picked, developed, keywords, color labels and
the metadata source. "Developed" says a sidecar of a developing program (DxO, ART) exists, "Edited" says
the person changed settings: two different facts, and "Edited" stays unknown for ART. "Edited" is true as soon as a sidecar of a known program says the photo was edited, and its share
(on the Counts and Comparison tabs too) is taken over the photos where it is known; a program that does not say (DxO
PhotoLab) leaves it unknown instead of false. The tab follows the filters of
the left panel.

## Comparison

Two groups, each with its own conditions, summarised side by side. The panel on the left is hidden on this tab,
because each group has its own: the filters of the other tabs are not applied here. Both summaries come from the
same engine calculation, so a difference is a difference between the photos. A measure that no photo of a group
has reads "no data" and is never written as zero; the tooltip of a value says on how many photos of the group it
stands.
