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

Choices are labels (text, whole numbers, `true` or `false`), so a query written for one dataset reads
the same on another. A misspelled filter is an error, never an empty filter.

Dimensions: `camera`, `lens`, `file_type`, `folder`, `context`, `subject`, `year`, `month`, `rating`,
`rejected`, `picked`, `edited`, `source`, `color_label`, `keyword`. Numeric dimensions:
`focal_length`, `aperture`, `iso`, `shutter_speed`.

## Operations

| `op` | Fields | Result |
|---|---|---|
| `describe` | - | `api_version`, `engine_version`, `loaded`, `rows`, the dimensions, measures and operations |
| `load` | `dataset` (the columnar form) | `rows`, `warnings`; a refused dataset leaves the previous one in place |
| `count` | `query` | `total`, and per dimension how many photos have the information |
| `histogram` | `query`, `dim`, optional `ranges` | `total`, `known`, `absent`, `unusable`, `rows` of `{key, count}` (with `min`, `max` for numeric buckets) |
| `matrix` | `query`, `rows`, `cols`, optional `measure` | `rows`, `cols`, `cells[row][col]` of `{photos, value, known, total}`, `classified`, `unclassified` |
| `summary` | `query` | medians, rates, average rating, and the most frequent focal lengths, lenses, keywords, sources, labels |
| `compare` | `query_a`, `query_b` | `a` and `b`, two summaries calculated the same way |
| `quality` | `query` | `photos`, `fields` (`field`, `group`, `known`, `absent`, `unusable`) and `groups` (`group`, `fields`, `complete`, `empty`) |

Measures: `count`, `median_focal_length`, `median_aperture`, `median_iso`, `median_shutter_speed`,
`average_rating`, `edited_rate`, `rejected_rate`, `picked_rate`, `keyword_rate`. Rates are between 0 and 1.

`keyword` and `color_label` cannot be a matrix axis: a photo would fall in several cells.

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
