# Walking the folders

`scanFolder` lists the images and the sidecar files of a watched folder, with their size and date. It opens and
reads nothing: reading is the work of the ExifTool and sidecar providers. Standard C++17, no Qt, the same on
Windows and Linux.

## Rules (morfPhoto's)

- **Images**: the 23 RAW extensions morfPhoto knows (`.arw`, `.cr2`, `.cr3`, `.nef`, `.raf`, `.dng`...) and the
  explicit types JPEG (`.jpg`, `.jpeg`, `.jpe`), TIFF, HEIC, PNG and WebP. The extension is read after the last
  dot and compared in lowercase, so `IMG.NEF` and `IMG.nef` are the same type. The file type is `raw`, `jpeg`,
  `tiff`, `heic`, `png`, `webp` or `other`.
- **Sidecar files**: `.xmp`, `.dop`, `.pp3` and `.arp` by default, a list the caller can change. A name that is only an extension (`.xmp`) is a sidecar. Reading their content is another provider's
  work.
- **Links**: a link to a file counts as a file (and says so); a link to nothing, and a link to a folder, are not
  followed.
- **Dates**: seconds since 1970, truncated, whatever clock the file system keeps (Windows counts from 1601, the
  difference is measured once).
- **Paths**: UTF-8 with forward slashes everywhere. `normalizedPath` gives a path the way the catalog keeps it (forward
  slashes, one slash between two names, none at the end, a network path keeping its two leading slashes, a relative path made
  whole from the folder the program runs in, a Windows drive letter in capitals; on Linux a backslash is a letter of a name and
  is kept): the program, the command line and any program that uses the engine write the same text for the same folder, so a
  folder is never watched twice. On Windows a folder is also found whatever the case of its name (`Photos` is `photos`), on
  Linux the case is a difference.

## Interruption

A network share or a removable disk can vanish during a walk. `stillAvailable` is asked every 256 entries
(`checkEvery`); when it answers no, or when the file system itself fails, the walk stops, `completed` stays false
and `error` says why. The caller never takes a short list for a full one, so no file is marked gone after an
interrupted walk.

## Around it

`isWithinRoots` tells whether a path is the root or under one of the allowed roots, after `..` and links are
resolved (a sibling with the same start, `photos2` next to `photos`, is not under `photos`; a name is compared
without case on Windows). `probeAccessible` tells whether a folder is reachable within a delay: a dead network
mount can block a plain check for minutes, so the check runs on its own thread and a late answer counts as no.

## How it is checked

`test_scanner` builds a tree (images in two cases, accents and spaces, three kinds of sidecars, noise, a
subfolder, links) and checks every rule above. A manual check (`tools/scan-diff`) compares the walk with
morfPhoto's original Qt scanner on a real library: 63,566 files and sidecars, the same set, the same types, sizes
and dates.

## Speed

On Windows the walk uses the system's own listing (`FindFirstFileEx`), which gives each entry's name, kind, size and
date in one call: about 63,000 files take about 0.5 s. The standard library, which asks the system again three times
per file, took about 16 s. Links and other reparse points (cloud placeholders included) are rare and go through the
standard library, so they are judged as before. On Linux the standard library's listing already carries the type.
