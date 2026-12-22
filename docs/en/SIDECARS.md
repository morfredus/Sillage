# Sidecars

A sidecar is a small file a photo program writes next to an image to remember what the person did
(a rating, a rejection, color labels, keywords, "edited"). The engine reads them through providers,
one per format, and merges them field by field. The engine itself never names a software.

Some programs keep this in a database of their own and write no file unless asked to. The libraries of digiKam, darktable and
Lightroom Classic can be read too, as more providers (`digikam`, `darktable-db`, `lightroom`) merged by the same rules: see
[INDEXING.md](INDEXING.md). Lightroom Classic is not checked on a real catalog yet.

## What is read

| Provider | File | Read |
|---|---|---|
| `darktable` | `IMG.ARW.xmp`, copies `IMG_02.ARW.xmp` | rating, rejection (a rating of -1), color labels, hierarchical keywords, edited (the history hashes differ), position, title, description, creator, rights, version name |
| `xmp` | `IMG.ARW.xmp` or `IMG.xmp` | the same fields in the generic XMP form: `xmp:Rating`, `xmp:Label`, `lr:hierarchicalSubject`, `digiKam:TagsList`, `dc:subject`, `crs:HasSettings`, `exif:GPS*`; the prefix a document uses does not matter, its namespace does |
| `lightcraft` | the same `.xmp` | `lc:flag`: `pick`, `none` or `reject`; any other value stays unknown. "Edited" from `lc:settings`: Lightcraft writes every tool at its default value for a photo nobody touched, so a photo is edited when a tool the person sets is away from its default (light, color, curve, mixer, grading, effects, optics, crop, masks, spots...). What the program fills in by itself (sharpening and color noise reduction per camera, the white balance read from the file, the lens profile) does not count, and a tool the reader does not know cannot make a photo look edited |
| `dxo` | `IMG.ARW.dop` | rating (1 to 5; 0 is "not rated" and says nothing, so it cannot hide the stars another sidecar holds), keywords, position, rights notice. "Edited" from `Settings.Overrides`: PhotoLab writes the applied preset under `Settings.Base` whatever the person did, and only what was changed from that preset under `Overrides`, so a photo is edited when `Overrides` is not empty. Checked on 10,418 real `.dop`: 10,137 have it empty, 281 hold real changes (haze removal, film rendering, crop, keystone, watermark, tone curve...) |
| `rawtherapee` | `IMG.ARW.pp3` | the stars (`Rank` 1 to 5; 0 is "not ranked" and says nothing), the color label, the trash flag (a rejection) and the keywords of the metadata panel; "edited" stays unknown, because the program writes a profile with default values as soon as an image is opened |
| `art` | `IMG.ARW.arp` | the same INI as RawTherapee, so the same fields (color label, trash flag, keywords); ART keeps no star rating in it, and "edited" stays unknown for the same reason; the file's presence says the photo was developed (see below) |
| `file` | the image itself | the XMP embedded in the image, given by the caller (read through exiftool in a later milestone); always ranked last |

A darktable file read while only the `xmp` provider is active is still used, as generic XMP.
`IMG.ARW.xmp` wins over `IMG.xmp`; `IMG_01.ARW.xmp` is copy 1 of `IMG.ARW`, unless an image named
`IMG_01.ARW` exists, in which case it is that image's own sidecar.

## Merging

For each version of a photo, a field comes from one of the providers that state it, and a rule says which. Two sidecars
can disagree (a rating of 4 in a `.dop`, 2 in a `.xmp`), and the rule settles it without a word:

- **By default, the most recently written sidecar wins**: the last software the person used holds the latest opinion. Two
  sidecars written at the same time (darktable and Lightcraft share one `.xmp`), or a sidecar with no known date, fall back to
  the order of the providers.
- **Or one provider is trusted** (Settings, Indexing, or `--prefer NAME` on the command line), for a person whose main cataloguer
  is that program: its sidecar wins whenever it states the field, and the others settle it between themselves by the first
  rule. A photo with no sidecar from that program follows the first rule too.
- The image's own embedded XMP always comes last. A rating of 0 in a `.dop` or a `.pp3` is "not rated" and states nothing, so it
  never hides the stars another sidecar holds.
- A new rule is applied at the next update of the index, which reads the sidecars again (the images are not opened).
- The date is the one of the file: a program that rewrites its sidecar whenever an image is opened looks recent without having
  changed its mind, and a copy tool that resets dates can reorder the files. Naming the main cataloguer avoids both.

Two fields
follow another rule: **rejected** is true as soon as one provider says so (a rejection in one program is a
gesture another cannot undo), and **edited** is true as soon as one provider says so. Both are false only
when at least one provider says so and none says the opposite. A provider that knows a field and finds it
empty (an empty keyword list) states it: an empty list is a known "none", not an unknown.

## The three states

`applyLibrary` fills the engine's fields from a merged result. A field nobody states is **Absent**. When one
of the photo's sidecars could not be read, the fields that stay empty are **Unusable** instead: that sidecar
may hold them. The quality report then separates "no sidecar says it" from "a sidecar says something that
cannot be read". Statistics use known values only, so neither state is ever counted as zero.

## Limits

- Files larger than 16 MB are not read. UTF-16 XMP is not read (it counts as unreadable); ISO-8859-1 is read
  when the XML declaration says so.
- A DOCTYPE is skipped and the entities it declares are not expanded. Only the five predefined entities and
  numeric references are.
- An XMP that breaks off keeps what was read before the break; one that breaks before its first
  `rdf:Description` is unreadable.
- Names are compared with ASCII case folding only.
- The `.dop` format is read from real PhotoLab 8 files; copies (virtual copies) are not read.
- The `.pp3` format is read from real RawTherapee 5.6 to 5.9 files (an INI file written by GLib). A list is `a;b;`
  with `\;` for a semicolon inside an item. An empty keyword list says nothing, so it does not erase the keywords
  another source knows.
- The `.arp` format (ART, a fork of RawTherapee) is read from real ART 1.26 files: the same INI as a `.pp3`, named
  `IMG.ARW.arp`. ART writes every tool section as soon as an image is opened, so a profile does not say whether the
  image was edited: a profile reset to ART's defaults is as full as an edited one, and ART computes some values itself (tone curve matched to the histogram, white balance, chroma denoise). The stars and the color label are not in the `.arp` but in `IMG.xmp` (the name without the image extension), which the `xmp` reader already takes.
- **Developed and edited are two states.** *Developed* (demosaiced) says a sidecar of a program that develops raw files exists:
  a `.dop` (DxO) or an `.arp` (ART) makes it true. It is false when the sidecars read come from no developing program (a bare
  `.xmp`, or none), and unknown when the photo has only the files of darktable, RawTherapee or Lightcraft, or a sidecar that cannot
  be read: when those files appear (at opening, or after a first adjustment) is not checked yet, so nothing is claimed. *Edited*
  says the person changed settings, and is known only where the file shows it. The value is worked out when the catalog is loaded,
  from the sidecars the index already holds: nothing to index again. A sidecar of a provider that is switched off does not exist
  for Sillage, so it does not count either.
- Not covered: software that keeps its data in a catalog instead of a file, and any format without a real file to
  read it from. A new format is one more provider.

## How it is checked

`test_sidecars` runs the readers on invented files. A second check, run by hand, compares them with morfPhoto's
original reader (Qt) on a real library: both read every sidecar of the same folders and their results are
compared image by image (sidecars found, readable or not, merged versions, sources, position).

## The crop

Four of the providers also tell the crop the person made, as the **share of the frame it keeps** (1 = no crop). The engine does not
store it in the catalog yet; the readers and the merge are in place (`ProviderRead.crop`, `cropShare`, `cropZoom`).

| Provider | Where | Notes |
|---|---|---|
| `art`, `rawtherapee` | `[Crop]`: `Enabled`, `W`, `H` | pixels of the processed image, so the full size of the frame is needed to make a share (ART's frame for a 6000 x 4000 raw is 6012 x 4016: the difference is under 1%). `Enabled=false` is a known "no crop" even if numbers remain |
| `darktable` | `darktable:history`, step `crop`, 24 hexadecimal bytes | four little-endian floats: left, top, **right**, **bottom** edges. The last enabled `crop` step before `history_end` counts; a history with no `crop` step is "no crop"; a compressed block is not read |
| `dxo` | `Settings.Overrides.CropRect = { x, y, w, h }` | fractions of the frame (not four edges). Without a crop in `Overrides`, the preset's (`Base`), normally the whole frame; `CropActive = false` is "no crop" |
| `lightcraft` | `lc:settings`, `crop.geometry.rect` | `x0`, `y0`, `x1`, `y1`, fractions of the frame |

The zoom of a crop is `1 / sqrt(share)`: exact when the crop keeps the ratio, a compromise when it changes it. DigiKam crops into a new file, not in a sidecar: the history it writes in the XMP of that file
(`digiKam:ImageHistory`, read level 7) holds the crop in pixels of the image it cropped and names the original. The saved file is
a copy ("derived") of a shot of the library: left out of the profile, and its crop becomes the original's, over the frame of the
original (no original in the library, a crop outside its frame, or a resize or a free rotation before the crop: unknown). The path of the
original in the history is never kept. A raw converted by digiKam may not have exactly the frame ExifTool tells for it (a
default crop of 6000 x 4000 against 6112 x 4064 with the margins of the sensor): the share can be off by a few percent. Luminar writes
no sidecar for a crop, so nothing is known for its photos.
