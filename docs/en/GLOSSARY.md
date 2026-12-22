# Glossary: the words of the program

The words of the window are the ones photographers already know from the cataloguers (Lightroom Classic, darktable,
digiKam, Capture One, Photo Mechanic), not the words of the engine. This page says which word stands for which field of the
engine, what the cataloguers say, and what is still open. French version: [docs/fr/GLOSSARY.md](../fr/GLOSSARY.md).

How it was checked: the **darktable 5.8 French manual** (collections and collection filters pages) was read in full for the
French words; the **Lightroom Classic** names come from search results (the Adobe help pages refused to be read); **digiKam**
names come from its documentation search results. **Capture One** (its support page on the Filters tool, read in full) and
**Photo Mechanic Plus** (the page of its searchable fields, read through a fetch) were checked in 0.12.0-beta.1; see the section
below. A word marked "not checked" comes from memory and must not be taken as a finding. Where the programs disagree, the most common word wins,
and the French words follow the French interface of the same programs.

## Fields

| Window (en) | Window (fr) | Engine (`query`, `dimension`) | What the cataloguers say |
|---|---|---|---|
| Camera | Boîtier | `camera` | darktable fr: "Boîtier" (checked). Lightroom fr: "Caméra" (search result) |
| Lens | Objectif | `lens` | darktable fr: "Objectif" (checked) |
| File type | Type de fichier | `file_type` | darktable fr: "Extension"; Lightroom: "File Type" (not checked) |
| Folder | Dossier | `folder` | darktable fr: "Dossier" (checked) |
| Capture date | Date de capture | `taken_at` (report), `year`, `month` | darktable fr: "Date de capture" (checked) |
| Rating | Note | `rating` | Lightroom fr: "Note" (search result); darktable fr: "Étoile", "notation" |
| Flag: Picked, Rejected | Drapeau : Sélectionnée, Rejetée | `picked`, `rejected` | Lightroom fr: filter "Marqueur", states "Marquées (sélectionnées)", "Non marquées", "Rejetées" (search result); digiKam: "Pick Label" with Pending, Rejected, Accepted |
| Edited | Retouchée | `edited` | darktable fr: "Historique" (modified or not) (checked) |
| Developed | Dématricée | `developed` | a sidecar of a developing program exists (DxO, ART), or a base says a raw was opened in its program (darktable); not a word taken from another program |
| Developed in, Edited in | Dématricée dans, Retouchée dans | `developed_in`, `edited_in` | the programs that did it ("darktable", "dxo"...), "none" when none did or when it cannot be told with certainty |
| Color label | Label couleur | `color_label` | darktable fr: "Label couleur" (checked); Lightroom fr: "Libellé" (search result); digiKam: "Color Label" |
| Keyword | Mot-clé | `keyword` | darktable fr: "Mot-clé" (checked) |
| Focal length | Focale | `focal_length` | darktable fr: "Longueur focale" (checked) |
| Aperture | Ouverture | `aperture` | darktable fr: "Ouverture" (checked) |
| Shutter speed | Vitesse d'obturation | `shutter_speed` | darktable fr: "Exposition" for the exposure time (checked) |
| ISO | ISO | `iso` | darktable fr: "ISO" (checked) |
| Exposure compensation | Correction d'exposition | `exposure_compensation` | darktable fr: "Biais d'exposition" (checked) |
| Exposure mode | Mode d'exposition | `exposure_program` | darktable fr: "Programme d'exposition" (checked); EXIF: ExposureProgram |
| Picture style | Style d'image | `picture_style` | no cataloguer field found; the name each make gives (Canon Picture Style, Nikon Picture Control) |
| Files of the shot | Fichiers de la prise de vue | `file_kind` | no equivalent: RAW only, JPEG only, RAW + JPEG, JPEG twin of a RAW |
| Lens kind | Type d'objectif | `lens_kind` | no equivalent: prime or zoom, told from the focal lengths used |
| Metadata source | Source des métadonnées | `source` | no equivalent: where a value came from (the file, a sidecar, a program) |
| Context, Subject | Contexte, Sujet | `context`, `subject` | morfPhoto and PhotoHub words |

## Changed in 0.12.0-beta.1

- **Date taken is now Capture date** (French "Date de prise de vue" became "Date de capture"): darktable and Lightroom both say
  "capture", and the French word is the one of the darktable manual.
- **Étiquette de couleur is now Label couleur** (darktable fr: "Label couleur"), as photographers say it. The plural is
  "Labels couleur".

## Decided: words where the cataloguers disagree

Six words where the programs do not agree, settled for the window:

- **Exposure mode** stays "Mode d'exposition": it is what photographers say, even if darktable, Lightroom and the EXIF name
  say "program".
- **Focale** stays "Focale", shorter in a chart and what people say (darktable says "Longueur focale").
- **Color label** becomes "Label couleur".
- **Correction d'exposition** stays (darktable says "Biais d'exposition").
- **Boîtier** stays: it is what photographers say, and the morfredus.fr pages should say it too (they sometimes say
  "appareil").
- **Drapeau** stays (Lightroom fr says "Marqueur"). Confirmed.

## Checked against Capture One and Photo Mechanic

What the two programs say, from their own documentation (English interface only; no French interface was read):

| Field | Capture One | Photo Mechanic Plus |
|---|---|---|
| Camera | "Camera model" (a filter to add) | "Model" (not said to be the camera body) |
| Lens | lens metadata, no exact label read | "Lens Used" |
| Focal length | "Focal length" (a filter to add) | not found |
| Aperture | not found | "Aperture (F-Stop)" |
| Shutter speed | not found | not found |
| ISO | not found | "ISO" |
| Exposure mode | not found | not found ("Exposure Compensation" exists) |
| Rating | "Rating" (stars) | "Rating" |
| Color label | "Color tag" (the tags are read in English only) | "Label" (and "Color Value") |
| Flag | not found | "Tag Status" |
| File type | "Format" | "File Type" |
| Date | "Date" | "Capture Time" (Year, Month, Day, Hour) |
| Edited | not found | not found |

No word of the window changes after this check: "Camera", "Lens", "Rating", "Color label", "File type" and "Capture date"
are the ones most of the five programs use. Two things worth knowing:

- **Photo Mechanic calls a flag a "tag"** ("Tag Status"), and Capture One has no flag in what was read (stars and color tags
  only). "Flag" stays, because Lightroom and digiKam say it.
- **Capture One says "Color tag"** where the others say "label". "Color label" stays: it is the word of Lightroom, digiKam,
  darktable and Photo Mechanic.

Still open: the labels Capture One uses for aperture, shutter speed, exposure mode and "edited" (its pages did not name them),
and the French words of both programs.
