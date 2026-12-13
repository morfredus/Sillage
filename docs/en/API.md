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
| `filters.<numeric dimension>` | a list of ranges `{"min":33,"max":60}`, both ends included |
| `excluded_cameras`, `owned_cameras` | cameras left out of the practice, cameras the photographer owns; a photo without a known camera is never removed by either |
| `drop_unknown_camera` | `true` with `owned_cameras`: the photos without a known camera are removed too, so only photos of an owned camera stay (default `false`) |

Choices are labels (text, whole numbers, `true` or `false`), so a query written for one dataset reads
the same on another. A misspelled filter is an error, never an empty filter.

Dimensions: `camera`, `lens`, `file_type`, `folder`, `context`, `subject`, `year`, `month`, `rating`,
`rejected`, `picked`, `edited`, `source`, `color_label`, `keyword`, `exposure_program`, `picture_style`, `file_kind`,
`lens_kind`. Numeric dimensions: `focal_length`, `aperture`, `iso`, `shutter_speed`, `exposure_compensation`.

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
| `matrix` | `query`, `rows`, `cols`, optional `measure` | `rows`, `cols`, `cells[row][col]` of `{photos, value, known, total}`, `classified`, `unclassified` |
| `summary` | `query` | medians, rates, average rating, and the most frequent focal lengths, lenses, keywords, sources, labels |
| `compare` | `query_a`, `query_b` | `a` and `b`, two summaries calculated the same way |
| `profile` | `query` | the practice of the photographer, see below |
| `quality` | `query` | `photos`, `fields` (`field`, `group`, `known`, `absent`, `unusable`) and `groups` (`group`, `fields`, `complete`, `empty`) |

Measures: `count`, `median_focal_length`, `median_aperture`, `median_iso`, `median_shutter_speed`,
`median_focal_length_35`, `median_exposure_compensation`, `average_rating`, `edited_rate`, `rejected_rate`, `picked_rate`, `keyword_rate`. Rates are between 0 and 1.

`keyword` and `color_label` cannot be a matrix axis: a photo would fall in several cells.

### Profile

`profile` describes a practice from the metadata of the selected photos, in one pass and with the same counting as
every other operation. A RAW and its JPEG twin (`file_kind` `jpeg_of_pair`) are one shot: the twin is left out of
every number, `photos` is the size of the selection and `shots` what is left. Every statistic comes with the photos it
stands on (`known`, `total`); a value nobody has is `null`, never 0.

- **Development**: `edited_rate`, `rejected_rate`, `picked_rate`, `average_rating`.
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
- **Equipment**: `cameras` and `lenses`, the eight most used, each with `shots`, `first_year` and `last_year`.

The engine never names a temperament: it reports what the metadata shows and leaves the reading to the person. The
exposure mode, the picture style and the compensation come from the shooting data of the files; a catalog indexed
before they were asked must be indexed again in full to fill them.

### Quality

`quality` says, for the selected photos, how much of each field is really there, in the three states of
a value: `known`, `absent` (nobody gave it) and `unusable` (given but unreadable). For every field the
three numbers add up to `photos`. The fields come in a fixed order, in three groups:

- `shooting`: `taken_at`, `camera`, `lens`, `focal_length`, `aperture`, `iso`, `shutter_speed_s`;
- `place`: `latitude`, `longitude`;
- `development`: `rating`, `rejected`, `edited_any`, `picked`, `keywords`, `color_labels`, `source`.

For each group, `complete` counts the photos that have every field of the group and `empty` those that
have none. In `development`, an empty photo is one that no sidecar or catalog says anything about; a
rating of 0 means "not rated" and is read as absent, never as a rating of zero. Use it to say on how many photos a statistic stands
before showing it.

## Command line

```
sillage-cli histogram --dataset photos.json --dim lens --filter rejected=false --from 2020
sillage-cli matrix --dataset photos.json --rows year --cols file_type --measure median_iso
sillage-cli summary --dataset photos.json --filter focal_length=33:60
sillage-cli quality --dataset photos.json --from 2020
sillage-cli serve --stdio --dataset photos.json
sillage-cli count --catalog catalog.db
sillage-cli index catalog.db --root D:/Photos --folder D:/Photos/2024 --provider xmp
```

`--catalog` reads the photos straight from a catalog (Sillage's or morfPhoto's) instead of a JSON dataset. `index` is not an
engine operation: it fills a catalog (see `INDEXING.md`) and prints its counts.

Each command builds one request and prints the `result`; `--raw` prints the whole response. Exit code
0 on success, 1 when the engine answers with an error, 2 on a usage mistake. On Windows the pipes are
binary: a message ends with a line feed, never a carriage return and a line feed.

## Not there yet

`apply_delta`, `series`, `drift`, `places` and `index` (see the architecture study) are not
implemented. JSON schemas for the requests and responses are still to be published.
