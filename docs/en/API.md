# API

The engine has one list of operations and one dispatcher. Three ways to call it give the same answers
byte for byte (a test checks it on every build):

| Form | For | Entry point |
|---|---|---|
| C++ | hosts written in C++ | `sillage::Engine` (`api/include/sillage/engine.h`), typed calls and `call(json)` |
| C | hosts in any other language | `sillage.h`: `sillage_create`, `sillage_call`, `sillage_free_string`, `sillage_destroy` |
| Command line | scripts, hosts that start a process | `sillage-cli`, one JSON request per line with `serve --stdio` |

The C interface carries every operation through one function, so adding an operation never changes
the header. Only the JSON contract below evolves, under its own version number.

## Request and response

A request is one JSON object, a response is one JSON object, on one line when streamed.

```json
{"v":1, "id":"7", "op":"histogram", "dim":"lens",
 "query":{"filters":{"rejected":["false"], "year":{"from":2020}}}}
```
```json
{"v":1, "id":"7", "ok":true,
 "result":{"total":2210, "known":1840, "absent":370, "unusable":0,
           "rows":[{"key":"XF35mmF2","count":912}, {"key":"XF16-55","count":501}]}}
```

- `v` is the contract version (1). A request without `v` means the current one; another value is
  refused with `unsupported_version`.
- `id` is returned as sent (any JSON value) so a host can match answers to requests.
- A failure is `{"ok":false, "error":{"code":..., "message":...}}`. Codes: `bad_json`, `bad_request`,
  `unsupported_version`, `unknown_op`, `no_dataset`, `bad_dataset`. Nothing throws through the interface.
- Every figure comes with its denominator. A value that no photo of the set has is `null`, never `0`:
  a statistic only counts the photos where the information is known, and says how many that is.

## The query

`query` is optional (no query: every photo).

| Field | Meaning |
|---|---|
| `filters` | a dimension name and a list of choices: an OR inside a dimension, an AND between dimensions |
| `filters.year` | a list of years, or a period `{"from":2020,"to":2022}` |
| `filters.place` | `{"step": 0.1, "cells": [[lat_index, lon_index], ...]}`: grid squares as `places` names them; a photo without a position never passes |
| `filters.<numeric dimension>` | a list of ranges `{"min":33,"max":60}`, both ends included |
| `excluded_cameras`, `owned_cameras` | cameras left out of the practice, cameras the photographer owns; a photo without a known camera is never removed by either |
| `drop_unknown_camera` | `true` with `owned_cameras`: the photos without a known camera are removed too, so only photos of an owned camera stay (default `false`) |

A filter on a dimension keeps only the photos whose value is known: a photo without a known camera never passes
`filters.camera`, whatever the choices. That is how "my cameras" is written in the window (the cameras are ticked, and the
filter is saved). `owned_cameras` is another mechanism, kept for the results of morfAnalytics: it removes the photos of other
cameras but keeps those without a known camera, unless `drop_unknown_camera` says otherwise.

Choices are labels (text, whole numbers, `true` or `false`), so a query written for one dataset reads
the same on another. A misspelled filter is an error, never an empty filter.

Dimensions: `camera`, `lens`, `file_type`, `folder`, `context`, `subject`, `year`, `month`, `rating`,
`rejected`, `picked`, `edited`, `developed`, `source`, `color_label`, `keyword`, `exposure_program`, `picture_style`, `file_kind`,
`lens_kind`, `make`, `unreadable` (`true` when the whole file could not be read; a JSON dataset gives it in a boolean column of the same name). Numeric dimensions: `focal_length`, `focal_length_effective` (the real focal length times the zoom of the crop the person made), `focal_length_35` (the 35 mm equivalent), `aperture`, `iso`, `shutter_speed`, `exposure_compensation`. The default focal length buckets are contiguous spans, from "≤15 mm" to "≥1000 mm".

A program that keeps a filter (the "my cameras" of a person) stores the `query` object as text: `filterToJson(filter)` writes it
and `filterFromJson(text, filter, &error)` reads it back, with the same rules and the same errors as a request. The text that
comes back is the same, and selects the same photos.

## Operations

| `op` | Fields | Result |
|---|---|---|
| `describe` | - | `api_version`, `engine_version`, `loaded`, `rows`, the dimensions, measures and operations |
| `load` | `dataset` (the columnar form) | `rows`, `warnings`; a refused dataset leaves the previous one in place |
| `count` | `query` | `total`, and per dimension how many photos have the information |
| `histogram` | `query`, `dim`, optional `ranges` | `total`, `known`, `absent`, `unusable`, `outside` (known values in no bucket), `rows` of `{key, count}` (with `min`, `max` for numeric buckets) |
| `matrix` | `query`, `rows`, `cols`, optional `measure`, `rows_ranges`, `cols_ranges` (own buckets `{min, max, label}` for a numeric axis) | `rows`, `cols`, `cells[row][col]` of `{photos, value, known, total}`, `classified`, `unclassified` |
| `summary` | `query` | medians, rates, average rating, and the most frequent focal lengths, lenses, keywords, sources, labels |
| `compare` | `query_a`, `query_b` | `a` and `b`, two summaries calculated the same way |
| `profile` | `query` | the practice of the photographer, see below |
| `profile_changes` | `query_a`, `query_b` | `changes`: what moved in the practice from `query_a` to `query_b`, see below |
| `profile_by_context` | `query` | the profile of the selection and one per context, with what sets each apart from the rest, see below |
| `af_map` | `query` | where the camera placed the AF area |
| `gear` | `query` | what each lens is used for, see below |
| `quality` | `query` | `photos`, `fields` (`field`, `group`, `known`, `absent`, `unusable`, `known_rate`), `groups` (`group`, `fields`, `complete`, `empty`) and `keyword_rules` (see below) |
| `places` | `query`, optional `step` (degrees, default 0.1) | `step`, `total`, `located` (photos with a known position), `cells` of `{lat_index, lon_index, photos}`, most photos first; a cell is the grid square whose south-west corner is `index * step` |
| `drift` | `query` | `years` (ascending) of `{year, photos, average_rating, edited_rate, rejected_rate, keyword_known}` (each rate or average with `value`, `known`, `total`) and `keywords`: the ten most used, each with `photos` and `per_year` aligned with `years` |
| `overview` | `query` | `photos`, `first` and `last` day, `cameras`, `lenses`, `focal_lengths` (how many different), `exif_usable` (camera known with at least one exposure setting) `incomplete` (a focal length, an aperture or an ISO is missing) and `with_library` (a sidecar or an XMP speaks of the photo) |
| `breakdown` | `query`, `dim`, optional `limit` (15) | `total` (how many values) and `rows` of `{key, photos, average_rating, edited_rate, rejected_rate}` (each with `value`, `known`, `total`), the most frequent first |
| `top_focals` | `query`, optional `limit` (12) | `rows` of `{key: "35 mm", count, min, max}`: the focal lengths most used, in whole millimetres |
| `timeline` | `query` | `first_year`, `last_year` and `cameras`, the most used first, each with `shots`, `years` (those with a shot), `first` and `last` month (`YYYY-MM`) |
| `set_context_rules` | `rules` | `rules`: how many; the keyword rules of the engine are replaced (works without a dataset), a refused text changes nothing |
| `context_rules` | - | the rules the engine holds, in the form `set_context_rules` takes |
| `keyword_usage` | `query` | `rows` of `{keyword, photos, context}`: the keywords of the photos as written, most used first, with the context the rules give each (empty when no rule lists it) |

Measures: `count`, `median_focal_length`, `median_aperture`, `median_iso`, `median_shutter_speed`,
`median_focal_length_35`, `median_focal_length_effective`, `median_focal_length_35_effective`, `median_exposure_compensation`, `average_rating`, `edited_rate`, `developed_rate`, `rejected_rate`, `picked_rate`, `keyword_rate`. Rates are between 0 and 1.

`keyword` and `color_label` cannot be a matrix axis: a photo would fall in several cells.

### Profile

`profile` describes a practice from the metadata of the selected photos, in one pass and with the same counting as
every other operation. A RAW and its JPEG twin (`file_kind` `jpeg_of_pair`), like a copy digiKam saved from another file (`derived`), are one shot, counted once (when the filters keep only the copy, it stands for the shot),
 `photos` is the size of the selection and `shots` what is left. Every statistic comes with the photos it
stands on (`known`, `total`); a value nobody has is `null`, never 0.

- **Development**: `developed_rate`, `edited_rate`, `rejected_rate`, `picked_rate`, `average_rating`.
- **Technique**: `median_focal_length`, `median_focal_length_35`, `median_aperture`, `median_shutter_speed`,
  `median_iso`, `median_exposure_compensation`; `top_focal_lengths_35` (whole millimetres, 35 mm equivalent);
  distributions in the default buckets, empty ones left out: `focal_lengths`, `apertures`, `shutter_speeds`, `isos`,
  `exposure_compensations`.
- **Concentration**: `top_focal_share` (share of the shots made at the three most used focal lengths) and
  `focal_lengths_used` (how many hold at least 2 % of the shots).
- **Habits**: `exposure_program` (`manual`, `program`, `aperture_priority`, `shutter_priority`, `creative`, `action`,
  `portrait`, `landscape`), `lens_kind` (`prime` or `zoom`, told from the focal lengths the lens was used at, from
  three shots), `file_kind` (`raw`, `jpeg`, `raw+jpeg`), `picture_style` (as the camera names it) and
  `styles_by_camera`, the most used styles of the six cameras with most shots.
- **Rhythm**: `by_year` (ascending), `by_month` (`1` to `12`), `by_weekday` (`mon` to `sun`) and `by_hour` (`00` to
  `23`), with their empty buckets kept so that a quiet month reads as a gap; `active_days` and
  `shots_per_active_day` (the median).
- **Equipment**: `cameras`, `makes` (the cameras with their models confused) and `lenses`, the eight most used, each with `shots`, `first_year` and `last_year`.
- **Focal lengths really used**: `focal_by_lens` and `focal_by_camera`, the eight with most shots each, with `label`,
  `shots`, `known` (those with a focal length), `lowest`, `median`, `highest` (35 mm equivalent, `null` when none is known),
  `top` (the five whole millimetres most used) and `ranges` (the usual focal lengths of the format, counted like `focal_lengths`).
- **Focal lengths by make**: `focal_by_make`, the eight makes with most shots, each with its twelve most used camera and lens
  pairings (grouped by camera), with `make`, `camera`, `lens`, `shots`, `known`, `lowest`, `median`, `highest` and `top` (the
  three whole millimetres most used), 35 mm equivalent. Shots without a camera or a lens are left out.
- **The crop the person made** (read from ART, RawTherapee, darktable, DxO and Lightcraft sidecars, see SIDECARS.md): `median_focal_length_effective`
  and `median_focal_length_35_effective` (the focal lengths times the zoom `1 / sqrt(share kept)`; a shot with no known crop keeps its
  real focal length), `focal_lengths_effective` (the real focal lengths by range, crop counted), `crop_known` (shots whose crop a sidecar tells,
  "no crop" included) and `cropped` (of those, the ones that keep less than the frame). In a JSON dataset the column is `crop_share`
  (0 to 1, 1 = no crop).
- **Computed and estimated focal lengths**: `focal_computed` and `focal_estimated`, how many of the shots with a known 35 mm equivalent
  have one that the camera did not write (computed by ExifTool from the crop factor, or estimated by Sillage), and the same two
  counts `computed` and `estimated` in each row of `focal_by_lens`, `focal_by_camera` and `focal_by_make`. A focal length, f-number,
  shutter speed or ISO of 0 or less is unusable, never known.
- **Subjects and contexts**: `subjects` and `contexts`, counted like any category, over the shots.
- **Observations**: `observations`, a list of figures the practice shows, each with `kind`, `subject`, `value`, `share`
  (0 to 1), `expected` (the share if the shots were spread evenly, 0 when there is no such reference) and `shots` (what the
  share is counted on). The list is empty below 30 shots for a figure; a kind is left out when its data is missing. The kinds:
  `aperture` (`value` is the f-number used most, to the tenth), `zoom_ends` (`subject` is the zoom with most shots, `share`
  the part made in the outer 15% of the range of focal lengths it was used at, at each end; 30% if the use were even),
  `season` (`value` is the first of the three consecutive months with most shots, 1 to 12, December wraps; `expected`
  25%), `weekend` (the part made on a Saturday or a Sunday; `expected` 2/7) and `main_camera` (`subject` is the camera with
  most shots, `value` how many cameras hold at least 5% of the shots). The engine returns figures, never sentences: the
  words belong to the program that shows them.

### Profile changes

`profile_changes` compares the practice in two sets of shots, usually two periods (`query_a` is the earlier, `query_b` the
later; each is a `query` with its own filters, for instance two `year` ranges). It returns `changes`, a list in a fixed order
of what moved, each with `kind`, `before`, `after`, `subject_before`, `subject_after`, `shots_before` and `shots_after` (what
the figure is counted on). A change is listed only when both sides stand on at least 30 shots and the figure moved. The
kinds: `focal_length` (35 mm equivalent), `aperture` and `iso` (the median, in `before` and `after`, when it differs),
`main_camera`, `main_lens` and `exposure_mode` (the most used one, in `subject_before` and `subject_after`, when it changed;
`shots_*` are its shots) and `edited` (the share of edited shots, 0 to 1, when it moved by five points or more). The list is
empty when nothing moved enough, or when a side has too few shots. Every other number is the `profile` of each query.

The engine never names a temperament: it reports what the metadata shows and leaves the reading to the person. The
exposure mode, the picture style and the compensation come from the shooting data of the files; a catalog indexed
before they were asked must be indexed again in full to fill them.

### Focus points

`af_map` (`Engine::afMap` in C++) returns `shots`, `located` (shots with a position), `columns`, `rows`, `landscape` and
`portrait` (each `shots` and `cells`, row by row from the top left), `median_size` (share of the frame the area covers, or
null), `modes` `{mode, shots}` and `cameras` `{camera, shots, located}`.

### Gear

`gear` (`Engine::gear` in C++, `sillage-cli gear`) returns `photos`, `shots`, `shots_with_lens`, `shots_with_context` (of
the shots with a lens) and `lenses`, most shots first. Shots are counted as in `profile`. Each lens has `lens`, `shots`,
`zoom`, `first_year`, `last_year`, `last_month`, `shortest`, `longest` and `most_used` (real focal lengths, whole
millimetres), `at_shortest` and `at_longest` (share of the shots at exactly those two, zooms only, `value` null under 30
shots), `average_rating`, `edited_rate`, `rejected_rate`, `crop_known`, `cropped`, `with_context` and `contexts`, each
`{context, shots, context_shots}`: `context_shots` counts the shots of that context over every lens. Nothing here is
advice, and only lenses seen in the photos appear.

### Profile by context

A library can hold several practices side by side, and one profile for all of them describes none. `profile_by_context`
(`Engine::profilesByContext` in C++, `sillage-cli profile-by-context`) returns, for the selection of `query`:

- `all`: the `profile` of the whole selection;
- `with_context`, `without_context` and `unreadable_context`: how many files of the selection have a context, have none
  (absent) and have one that could not be read (unusable), so that no figure looks more exact than the data;
- `ambiguous`: how many files match the keywords of more than one rule (they carry the context of the first rule); 0 when
  no rules were applied;
- `contexts`: one entry per context, the one with most shots first and equal counts in name order, each with `context`
  (the name), `profile` (the `profile` of its files) and `against_rest`: what moved from the rest of the selection
  (`before`) to this context (`after`), in the form of `profile_changes` and under the same rule (stated only when both
  sides stand on at least 30 shots).

The engine never says what a context is, professional or personal for instance: the names come from the folder files or from
the keyword rules the person wrote. The other filters of the query apply to every profile.

### Quality

`quality` says, for the selected photos, how much of each field is really there, in the three states of
a value: `known`, `absent` (nobody gave it) and `unusable` (given but unreadable). For every field the
three numbers add up to `photos`, and `known_rate` is `known` over `photos` (0 to 1, 0 when there is no photo): the share is
the engine's, a window only writes it. The fields come in a fixed order, in three groups:

- `shooting`: `taken_at`, `camera`, `lens`, `focal_length`, `aperture`, `iso`, `shutter_speed_s`;
- `place`: `latitude`, `longitude`;
- `development`: `rating`, `rejected`, `edited_any`, `picked`, `developed`, `keywords`, `color_labels`, `source`.

For each group, `complete` counts the photos that have every field of the group and `empty` those that
have none. In `development`, an empty photo is one that no sidecar or catalog says anything about; a
rating of 0 means "not rated" and is read as absent, never as a rating of zero. Use it to say on how many photos a statistic stands
before showing it.

### Contexts from keywords

The `context` dimension can follow the keywords the photos already carry, through rules the host gives to the engine. A rule
says "these keywords give this context"; a photo gets the context of the first rule (in the order of the list) that one of
its keywords matches, so a photo has one context and nothing is counted twice. Keywords stay a dimension of their own. A
keyword is compared without regard to case, accents or spacing (`Street`, `street`, `Rue`/`rue`), and its spelling is never
changed.

```
{"version": 1, "priority": "keywords",
 "rules": [{"context": "Trips", "keywords": ["Voyage", "Vacances", "Week-end"]},
           {"context": "Street", "keywords": ["street photography", "rue"]}]}
```

- `priority` says which source gives the context when both have one: `keywords` (the default) or `folder`, the context file
  of the folder (`.morfphoto.json`). The other source fills the photos the first one says nothing about. With no rule, the
  context is the one of the folder files.
- The rules are kept by the engine across loads and replaced as a whole. The host stores them in its configuration;
  `contextRulesToJson` and `contextRulesFromJson` write and read that text in C++.
- A photo with unknown keywords (or a sidecar nobody could read) has no context from the keywords, and a photo whose keywords
  no rule lists has none either: that is no error, it keeps its keywords. `quality` says how much of it there is, in
  `keyword_rules`: `active`, `with_keywords` (photos that carry keywords), `unassociated` (of those, how many have no keyword
  that a rule lists) and `ambiguous` (how many have keywords of more than one rule: the first rule gave them their context).
- `keyword_usage` is what a window needs to build the rules: the keywords of the catalog, how many photos carry each, and
  the context each gives.

## Command line

```
sillage-cli histogram --dataset photos.json --dim lens --filter rejected=false --from 2020
sillage-cli matrix --dataset photos.json --rows year --cols file_type --measure median_iso
sillage-cli summary --dataset photos.json --filter focal_length=33:60
sillage-cli quality --dataset photos.json --from 2020
sillage-cli keyword-usage --catalog catalog.db --context-rules rules.json
sillage-cli serve --stdio --dataset photos.json
sillage-cli count --catalog catalog.db
sillage-cli index catalog.db --root D:/Photos --folder D:/Photos/2024 --provider xmp
```

`--catalog` reads the photos straight from a catalog (Sillage's or morfPhoto's) instead of a JSON dataset. `--context-rules FILE` gives
the keyword rules (a JSON file, see above) to every analysis command. `index` is not an
engine operation: it fills a catalog (see `INDEXING.md`) and prints its counts. It can also read the libraries of other programs
(`--digikam`, `--darktable`, `--lightroom`, see `INDEXING.md`).

Each command builds one request and prints the `result`; `--raw` prints the whole response. Exit code
0 on success, 1 when the engine answers with an error, 2 on a usage mistake. On Windows the pipes are
binary: a message ends with a line feed, never a carriage return and a line feed.

## Not there yet

`apply_delta` and `index` (see the architecture study) are not
implemented. JSON schemas for the requests and responses are still to be published.
