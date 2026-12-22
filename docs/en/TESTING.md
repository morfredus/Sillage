# Testing

Every test is one executable that returns 0 when all its checks hold (no framework). `ctest` runs
them all, on Windows and Linux, without Qt.

## The libraries of other programs

`test_digikam` and `test_darktable_lightroom` read small bases made by the test itself, then run an indexing pass (which needs
ExifTool). The darktable tables are those of a real library; the Lightroom ones are not taken from a real catalog, so this
test proves the reader, not that Lightroom writes its catalog that way.

## Non-regression against the Photo page of morfAnalytics

The engine must give the same numbers as the page it replaces. `test_characterization` checks it
with data that can be published:

| File | Role |
|---|---|
| `tests/characterization/synthetic-dataset.json` | 600 invented photos (cameras, lenses, keywords), with missing values on purpose. Made by `tools/oracle/make-synthetic.js` with a fixed seed. |
| `tests/characterization/cases.json` | The questions: 28 filter scenarios, 9 pairs of axes with 7 measures, 4 group summaries. |
| `tests/characterization/golden.json` | The answers of the original page code, as numbers only. |
| `tests/characterization/test_characterization.cpp` | Runs the same questions through the engine and compares everything. |

The test reads `golden.json`; it never runs JavaScript, so building and testing need no Node.

### Refreshing the expected results

Only needed when the page changes on purpose, or when a question is added to `cases.json`:

```
node tools/oracle/make-synthetic.js
node tools/oracle/run-oracle.js <path to morfAnalytics>/src/pages/PhotoPage.cpp
```

`run-oracle.js` reads the page source from the given checkout, pulls out the functions it needs by
name and runs them unchanged on the synthetic dataset. The page code is **not** copied into this
repository, only the numbers it produced. A real photo library is never used here: it holds
positions and file names that must not enter a repository.

### What the comparison allows

- **Neutral keys.** The page shows French labels (`retouchée`, `août`, `4 ★`); the engine returns
  neutral keys (`true`, `8`, `4`) and leaves the wording to the interface. The oracle translates the
  page labels to neutral keys before writing `golden.json`.
- **Numbers** match within a relative `1e-9` (a median or a mean is not added in the same order).
- **Ties in a top list.** Two labels with the same count come in an arbitrary order in the page
  (order of first appearance). The test checks each rank's count, and that the label returned
  really has that count. The engine breaks ties the same way on every machine (by value).
- **A rating of 0.** The engine reads it as "not rated", that is absent; the page counts it as a rating.
  This is the one deliberate difference between the two: the oracle applies the engine's rule to the
  data it hands to the page (every 0 rating becomes missing), so both answer the same question.

### Quick check that the test can fail

Change one number in `golden.json` (for example `"selected":600` to `601`): the test must name the
scenario and fail. Then run `run-oracle.js` again to restore the file.
