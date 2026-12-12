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
File, New catalog asks for a name and a place and opens the indexing window on the new file; a name that exists is
opened, never overwritten, so a catalog is only ever added to. Choose the dimension to group by; the chart
shows the twenty most frequent values and one bar for all the others. Under the chart, the caption gives how many
photos have the information, lack it, or carry a value that could not be read.

## Indexing from the window

File, Index photos (Ctrl+I) opens the window that reads photo folders into a catalog, the same pass as
`sillage-cli index`. It proposes the catalog in use (or any file, created when missing), lists the folders the
catalog already watches, lets more folders be added, and offers the sidecar sources (darktable, XMP, DxO PhotoLab,
Lightcraft, RawTherapee), a "read every photo again" option and the ExifTool program (the window says whether it is found).
Start runs the pass in its own thread, so the window stays responsive: the pass lists the
folders first ("Counting the photos...") so that its total is exact from the first photo on, then two bars move after
each photo: the whole pass, with the count "X / N photos processed", and the folder in progress, which starts again at
each folder. Stop ends the
pass after the photo in hand; what was read is kept and nothing is marked gone. When the pass ends, the main window
loads the catalog again, and the summary gives the photos seen, new, updated, gone and in error. Closing the window
during a pass stops it first.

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

- **File**: New catalog (Ctrl+N), Open catalog (Ctrl+O), Open recent, Index photos (Ctrl+I), Show the catalog in its
  folder, Quit (Ctrl+Q). The same Quit sits as an icon button (no text, its tooltip names it) at the top right of the
  menu bar, in the style of the other programs of the family.
- **Settings**: Watched folders and Settings (Ctrl+,).
- **Help**: Help (F1), Check for updates, About.

The size and the place of the main window are remembered and come back at the next start.

Watched folders lists the folders of the open catalog with their photo count and last pass. Stop watching takes a
folder out of the analyses the way morfPhoto does: nothing is erased, neither in the catalog nor on the disk, and
Watch again brings it back at the next indexing pass.

Settings holds the language, the place of the catalogs, the new-version check and the file manager entry. The
language is chosen there; the program offers every translation file it finds.

## New versions

Off by default, as the program sends nothing on its own. When switched on in the settings, it asks the GitHub
releases of the project once a day, a few seconds after starting, and says so only when a newer version exists,
with its release notes in the language of the program and a link to the download page. A second box also announces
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

The second command is a developer tool: it opens the windows in each language, saves them and exits, using its own
settings so those of the person who runs it are untouched. A test checks that every topic exists in every page and
that every image a page points to exists, in that page's language.

## Languages

The source texts are English. A language is one file, `app/i18n/sillage_<code>.ts`, embedded in the program; the
language list of the settings shows the files it finds, each under its own name (the translation of "English" in the context
`Languages`). To add one, copy `sillage_fr.ts`, translate the entries and rebuild. The engine never returns a
sentence, only neutral keys (`true`, `8`, `xmp`), and the window turns them into words, so no translation can
change a result.

The language is saved with the other settings of the program and defaults to the system's.

## Filters

The panel on the left lists, for each category, the values the catalog holds, with how many photos each has.
Checking values keeps the photos that have one of them in every category that has a check; the two year boxes
bound the years (the lowest value of a box means no limit). The panel does not select anything itself: it builds
an engine `Filter` and the window passes it to the engine, so the counts, the chart, the table and the number of
selected photos in the status bar all come from the same selection. Clearing the filters empties every check.

## Cross table

Choose the rows, the columns and what each cell shows: the number of photos, the median of a focal length,
aperture, ISO or shutter speed, the average rating, or the share of edited, rejected, picked or keyworded photos.
Keywords and color labels cannot be an axis, because one photo may carry several. The colour of a cell follows its
value against the biggest of the table. A hatched cell means that no photo of it has the information, which is
not the same as zero; the caption gives how many photos could not be placed because an axis value was missing or
unreadable. Hovering a cell gives its photos. The map is QPainter code like the bar chart: `layoutHeat` places the
cells and `paintHeat` draws them on any painter, so a test checks both in an image.

## Data quality

One row per field of the engine's report (date taken, camera, lens, focal length, aperture, ISO, shutter speed,
latitude, longitude, rating, rejected, edited, picked, keywords, color labels, metadata source): how many selected
photos have the information, how many lack it and how many carry a value that cannot be read, with the known
share. Missing and unreadable are kept apart on purpose: a missing value is information no file gives (neither the
photo nor a sidecar), an unreadable one is there but its file cannot be read or does not follow the format, which is a
defect to look at (it is written in red). The engine names them `absent` and `unusable`. Under the table, each group
of fields (shooting, place, development) tells how many photos have every field known and how many have none known. The tab follows the filters of
the left panel.

## Comparison

Two groups, each with its own conditions, summarised side by side. The panel on the left is hidden on this tab,
because each group has its own: the filters of the other tabs are not applied here. Both summaries come from the
same engine calculation, so a difference is a difference between the photos. A measure that no photo of a group
has reads "no data" and is never written as zero; the tooltip of a value says on how many photos of the group it
stands.
