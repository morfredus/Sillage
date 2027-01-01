# The indexing pass

`runIndex` brings the catalog up to date with the watched folders. It orchestrates the providers (the folder
walk, ExifTool, the sidecar readers, the catalog) and applies no photographic rule of its own: the rules are
morfPhoto's, step for step, so both programs can index the same library into the same base.

## One pass

For each active folder, in order:

1. **Checks**: the folder is under its allowed root; the root is reachable (answered within a delay).
2. **Walk**: the images and the sidecar files are listed. A file outside the allowed roots is ignored.
3. **Reading**: a new file is read by ExifTool and inserted. A known file is read again when its size or date
   changed (always, in full mode); otherwise it is only marked seen. A file whose read fails is counted and
   logged, and keeps its old values: a hiccup never erases what is known.
4. **Library** (when providers are given): each image's sidecars are matched by name, and read again only when
   the digest of their names, sizes and dates changed, or when the image itself changed (a full pass reads every image again but not the sidecars that did not move: each
   one costs a round trip on a network share). The embedded XMP comes
   from the ExifTool answer already stored, with no second reading of the image.
5. **Gone files**: a file no longer listed is marked missing, except on a removable disk (its absence is normal).

## What it never does

- **Mark files gone after a partial walk.** If the source vanishes mid-pass, or the file system fails, the folder
  is left as it is and the pass ends "interrupted". The same goes for a root that is unreachable from the start.
- **Report a pass as done when the catalog refused writes.** A write that fails (a full disk, a catalog locked by another
  program) is counted, and the pass ends "incomplete" with `writeFailures` and the count of errors raised; after 25 failures
  it gives up, as reading the rest for nothing could take hours. A pass that cannot even be recorded in the catalog ends
  "failed" and reads nothing.
- **Hold the base locked while ExifTool works.** Writes go by batches (200 files or one second), and a batch is
  closed around each slow read, so another program can write between two files.
- **Change a photo or a sidecar.** The pass only reads them.

## Stopping a pass

`IndexOptions::cancelled` is asked before each folder and before each file; when it returns true the pass stops, ends
"interrupted", keeps what it read, and marks nothing gone (a part of a folder says nothing about the rest). The
application's Stop button uses it. The next pass picks up where the data stops.

## Progress

The pass lists every folder once before it reads anything (phase `counting`, with the folders listed so far), so the
total of the whole pass is exact from the first file on and never moves; the listing costs far less than the reads.
Then, in phase `indexing`, the callback receives the folder in progress with its own count (`folderFilesSeen` out of
`folderFilesTotal`, back to zero at each folder) and the files handled in the whole pass out of the total. The counter
moves after each file ExifTool reads, not every few files, so a slow share never looks stuck.

## The library digest

A photo's library is read again only when its digest changes: SHA-1 of the providers in use and of each matched
sidecar's name, size and date, written as morfPhoto writes it. A base made by either program is therefore
understood by the other, and a new provider or a touched sidecar is noticed.

## digiKam's own library

digiKam keeps ratings, labels and tags in its base (`digikam4.db`, SQLite), and writes them into the files only if the person asked
it to. With `digikamDb` in the indexing options (`--digikam FILE` on the command line), the base is read, **read only**, as one more
source of the photo library under the provider `digikam`: rating (`-1` and `0` both mean not rated), rejected and picked (from the
pick labels), color labels (red, yellow, green, blue and magenta, which the engine calls purple; orange, gray, black and white have
no place in the engine's five colors), keywords (the tag tree, joined with ` | `, a named person included, digiKam's own tags and
unnamed faces left out) and the position.

- **Which photo is which.** The base stores the collection and the path inside it; the engine rebuilds the full path and matches
  it, ignoring case, with the files of the watched folders. digiKam writes the collection relative to its disk (`/Users/me/Pictures` is
  `C:/Users/me/Pictures` on Windows). The disk is found from the mount point the collection's identifier names (a network share always does),
  else by trying the drives one by one (Windows) or the mounted disks (`/mnt`, `/media`, `/media/<user>`, `/run/media/<user>`, `/Volumes`). A collection that cannot be found is reported in
  `IndexResult::warnings` and its photos are simply unknown to digiKam; `digikamRoots` (`--digikam-root FROM=TO`) places it by hand.
- **Who wins.** The sidecars first, digiKam fills what they do not state; a sidecar that states labels or keywords, even an empty list,
  hides digiKam's. `preferredSidecar = "digikam"` (`--prefer digikam`) puts digiKam first.
- **Read again when digiKam changes.** What the base says of a photo is part of its library digest.
- **Not read.** Titles and captions, copyright, the version history, faces and the trash (images with a status other than visible are
  ignored). A MySQL base is not read: only the SQLite file.
- **Checked** on a real base (DBVersion 17, 26,257 images): over an album whose XMP digiKam also wrote, the library read from the base
  (`--prefer digikam`) and the library read from the XMP give the same rating, rejection, pick, labels and keywords for the 74 photos.

## The libraries of darktable and Lightroom Classic

They are handled like digiKam's: read **read only**, on request, as more sources. The sidecars come first and the base fills what they
do not state; `--prefer darktable-db` or `--prefer lightroom` reverses that. What the base says of a photo is part of its digest, so a
change is read again at the next pass.

| | darktable | Lightroom Classic |
|---|---|---|
| Option | `darktableDb` (`--darktable library.db`) | `lightroomCatalog` (`--lightroom CATALOG.lrcat`) |
| Provider | `darktable-db` | `lightroom` |
| Rating and rejection | yes | yes |
| "Picked" flag | does not exist | yes |
| Color labels | yes | the names of the default sets in English, French, German, Spanish and Italian; another name stays unknown |
| Keywords | yes, names read from `data.db` next to `library.db`; darktable's own are left out | yes, as a tree |
| Position | yes | yes |
| Crop | yes, decoded as in a sidecar | yes, straightened included (the size Lightroom keeps) |
| "Edited" | yes, as darktable itself tells it | unknown |
| Copies | duplicates are versions | virtual copies are versions |

- **Close the program.** darktable and Lightroom keep their base locked while they run. The pass then does not start, and says why.
  Going on without the base would erase from the photos what it had given them.
- **Moved folders.** Both bases hold full paths. A folder that is not on the machine is reported; `--darktable-root FROM=TO` and
  `--lightroom-root FROM=TO` replace the beginning of the path.
- **Not read.** Titles, captions, copyright, collections.
- **Checked** for darktable on a library made by darktable 4.6.1.
- **Not checked yet** for Lightroom Classic on a real catalog. Adobe does not document this database: the tables read are the ones other
  programs that read catalogs use. Everything beyond the images and their folders is optional, and a table that is not as expected is
  reported.

## Folder context

Each folder of photos may hold a `.morfphoto.json` (contract `morfphoto-context/2`): the kind of outing (context)
and what it shows (subject), plus an optional motif and description. The pass reads it when it is new or its date
changed, and forgets it when it is gone. `schema` and `context` are required, `subject` too from schema 2; a missing
one makes the file invalid and is logged as a `context` error. A value outside the vocabulary (7 contexts, 6
subjects) is kept as written, in upper case, and logged as a warning: it is never converted. A newer schema is
read as well as possible. The file stays the truth; the catalog only keeps a copy that can be rebuilt.

## From the command line

```
sillage-cli index catalog.db --root D:/Photos --folder D:/Photos/2024 --provider darktable --provider xmp
sillage-cli count --catalog catalog.db
```

`index` creates or migrates the catalog, adds the folders given with `--folder` (they are remembered for the next
pass), runs one pass and prints its counts as JSON; progress goes to the error output. Without `--folder`, the
folders already in the catalog are indexed again. `--prefer NAME` trusts one sidecar reader when two disagree (the most
recently written one wins otherwise; see [SIDECARS.md](SIDECARS.md)). `--full` reads every file again, `--exiftool FILE` names the
binary. `--catalog` lets the analysis commands read the photos straight from a catalog made by Sillage or
morfPhoto, with no JSON dataset in between.

The libraries of other programs are given by their file, each with its `-root` option for folders that moved:

```
sillage-cli index catalog.db --root D:/Photos --folder D:/Photos --digikam digikam4.db
sillage-cli index catalog.db --darktable library.db --darktable-root /old/disk=/media/me/disk
sillage-cli index catalog.db --lightroom "Lightroom Catalog.lrcat" --prefer lightroom
```

A library given once is not remembered: give it again at each pass, or the photos are read again without it.

## Not covered yet

Watching the folders for changes: a pass runs when it is asked for.

## How it is checked

`test_indexer` runs the whole pass against a real ExifTool on tiny JPEG files: first pass, nothing read again on the
second, a changed file, a vanished and a returned file, full mode, an unreachable source, selected folders, the
allowed roots, the library off, ExifTool missing. A manual check (`tools/index-diff`) indexes a year of a real
library and compares the dataset with morfPhoto's own export of the same photos: 1,237 photos matched by
fingerprint, every cell and state identical.
