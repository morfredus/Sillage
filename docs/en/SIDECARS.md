# Sidecars

A sidecar is a small file a photo program writes next to an image to remember what the person did
(a rating, a rejection, color labels, keywords, "edited"). The engine reads them through providers,
one per format, and merges them field by field. The engine itself never names a software.

## What is read

| Provider | File | Read |
|---|---|---|
| `darktable` | `IMG.ARW.xmp`, copies `IMG_02.ARW.xmp` | rating, rejection (a rating of -1), color labels, hierarchical keywords, edited (the history hashes differ), position, title, description, creator, rights, version name |
| `xmp` | `IMG.ARW.xmp` or `IMG.xmp` | the same fields in the generic XMP form: `xmp:Rating`, `xmp:Label`, `lr:hierarchicalSubject`, `digiKam:TagsList`, `dc:subject`, `crs:HasSettings`, `exif:GPS*`; the prefix a document uses does not matter, its namespace does |
| `lightcraft` | the same `.xmp` | `lc:flag`: `pick`, `none` or `reject`; any other value stays unknown |
| `dxo` | `IMG.ARW.dop` | rating, keywords, position, rights notice; "edited" stays unknown, because PhotoLab writes a `.dop` as soon as an image is opened |
| `rawtherapee` | `IMG.ARW.pp3` | the stars (`Rank` 1 to 5; 0 is "not ranked" and says nothing), the color label, the trash flag (a rejection) and the keywords of the metadata panel; "edited" stays unknown, because the program writes a profile with default values as soon as an image is opened |
| `file` | the image itself | the XMP embedded in the image, given by the caller (read through exiftool in a later milestone); always ranked last |

A darktable file read while only the `xmp` provider is active is still used, as generic XMP.
`IMG.ARW.xmp` wins over `IMG.xmp`; `IMG_01.ARW.xmp` is copy 1 of `IMG.ARW`, unless an image named
`IMG_01.ARW` exists, in which case it is that image's own sidecar.

## Merging

For each version of a photo, a field comes from the best ranked provider that states it. Two fields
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
- Not covered: software that keeps its data in a catalog instead of a file, and any format without a real file to
  read it from (ART `.arp` looks like `.pp3`, but no real file was available to check it). A new format is one
  more provider.

## How it is checked

`test_sidecars` runs the readers on invented files. A second check, run by hand, compares them with morfPhoto's
original reader (Qt) on a real library: both read every sidecar of the same folders and their results are
compared image by image (sidecars found, readable or not, merged versions, sources, position).
