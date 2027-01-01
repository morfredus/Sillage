# ExifTool

ExifTool is the tool that reads the shooting data inside an image (date, camera, lens, focal length,
aperture, shutter speed, ISO, position) and the XMP the image carries. The engine does not link it: it asks
it, through a process, and interprets the answer. This page covers both halves (`providers/exiftool`: the part that needs no process, and the session that runs it); the process is described under "Running it", and the folder walk comes in the next step of the standalone indexing.

## What is asked

One JSON answer per image. ExifTool is asked for **every** tag (`-all -G1:4 -a`) and Sillage keeps those of a fixed list
(`kTags` and `kLibraryTags`, `providers/exiftool/src/exiftool.cpp`): 147 entries, that is 129 tag names, 17 entries of them for
the library (XMP and IPTC). Asking for tags one by one cost about 0.15 to 0.3 ms per tag and per photo; only the 28 whose
numeric value is needed (`#`) are still named, before `-all`. Tags are stored under their bare name: when several share a
name, the first of the list wins, and with no group asked it is the one ExifTool prefers. The date is asked in ISO form
(`2024-06-15 14:23:01`), which changes the format, not the instant. The shutter speed is kept readable (`1/250`) and numeric.
The ISO is taken from the explicit EXIF tag: on some Ricoh and Pentax bodies a bare ISO is the maker note's index instead of
the value. With the library off, its XMP and IPTC tags are dropped.

Since read level 10 the list also takes flash, white balance, metering, focus, bursts, shutter, stabilisation, the place
written in IPTC or XMP, and more. Most are not shown yet: they are kept so that a later version does not need the photos read
again. Adding a name to the list still needs a reread, since only listed tags are kept.

The shooting habits are asked too: the exposure mode as the EXIF number (`ExposureProgram#`), and the picture style under the name each make gives it (Fujifilm film simulation, Nikon Picture Control, Sony creative style, Panasonic photo style, Olympus picture mode, Pentax and Ricoh image tone, `PictureStyle`), with explicit groups so that a tag of the same name used for something else by another make is not read as a style. A text like `Unknown (47385)` is no style either: it is what ExifTool prints for a code it has no name for (a Ricoh GR III writes one in `ImageTone`), so the style stays absent. They are read afterwards from the raw tags kept in the catalog (`applyShootingExtras`), so a photo indexed before they were asked has none of them until it is read again in full.

## What is returned

Values are kept as ExifTool presents them: nothing is corrected, rounded or grouped. A blank text is not a
value. A number may arrive as a JSON number or as text; both are read. The ISO is rounded to the nearest
integer. Every returned tag except the file name is kept as raw JSON, so the embedded XMP is read from it
afterwards, without reading the image a second time.

## The three states

- ExifTool answered and the field is there: **known**.
- ExifTool answered and the field is not there: **absent**.
- ExifTool could not read the file (damaged, unsupported, timed out), or returned a date that cannot be
  understood: **unusable**. The file exists; it is the information that cannot be told.

## Running it

`ExifToolSession` keeps one ExifTool process open (`-stay_open`) and sends the files one by one; the process is
started with the operating system's own API (`posix_spawn` on Linux, `CreateProcess` on Windows), without
Qt. An answer ends at a numbered marker. If ExifTool does not answer in time (15 s without a byte), or the
process disappears, it is killed and a new one starts for the next file, so one bad file cannot shift the
answers of the ones after it. Without `-stay_open` (or when the persistent process cannot start) each file
gets its own process, with the arguments sent on its input rather than the command line: on Windows ExifTool
does not read a non-ASCII file name from the command line. ExifTool's error output is discarded.

A file that ExifTool cannot parse (a `.jpg` that is not one) comes back as answered with nothing in it, because
ExifTool only warns about it on its error output; a missing file, on the other hand, is an error answer.

## Protocol guards

ExifTool's argument stream is one argument per line, so a file name with a line break could inject
arguments (such as an option that overwrites the original) and is refused. In `-stay_open` mode a name
starting with a dash would be read as an option and is refused too; a one-shot run protects it with `--`
instead. That `--` must never be sent in `-stay_open` mode: the `-execute N` line that follows would be taken
for a file name and ExifTool would never answer. The end of an answer is a marker (`{ready3}`) that counts
only when it fills a whole line, so that a file name containing it cannot cut the reading short.

## How it is checked

`test_exiftool` runs on invented answers. A manual check (`tools/exiftool-diff`) compares the reading and the
embedded XMP with morfPhoto's original code on real ExifTool output: 8,033 images from seven makes (Fujifilm,
Nikon, Sony, Google, Ricoh, Canon, Apple), no difference. ExifTool must be installed to produce that output;
the engine's build and tests never run it.
