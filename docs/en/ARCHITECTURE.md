# Architecture

([Version française](../fr/ARCHITECTURE.md))

This page states the rule that structures the code. Detailed design (data model, interfaces,
operations) will be written here as each milestone lands.

## Origin of the engine

The business rules of the engine are not new: they come from two existing projects of the same author, and the
engine is their consolidation into one standalone component.

- **From morfPhoto**: the reading of sidecars and the merge of their providers (darktable, generic XMP,
  Lightcraft, DxO PhotoLab), the matching of sidecars to images, the rules that decide which provider wins for
  each field, and the columnar dataset format an application can hand over. morfPhoto is the service that
  indexes a photo library; its Qt code was read, its rules kept and rewritten in standard C++ without Qt.
- **From morfAnalytics (Photo page)**: the statistics themselves: filters, counts, histograms, cross
  tabulations, group summaries. They lived in JavaScript inside the page; the engine computes them in C++.
- **New in the engine**: the three-state value (known, absent, unusable), the data quality report, the public
  interfaces (C++, C, JSON, command line) and the independence from any interface or host application.

morfPhoto and morfAnalytics stay the reference: the engine is checked against them (see
[TESTING.md](TESTING.md) and [SIDECARS.md](SIDECARS.md)), and a result that differs from theirs is a defect to
explain, not a feature. No code is copied from them: the rules are carried over, the implementation is rewritten.

## One rule

**One implementation of every business rule, several ways to call it.**

```
        app/ (Qt 6 Widgets)        cli/            host software (C++, C, JSON)
                  \                  |                  /
                   +------- api/ (one operation dispatcher) -------+
                                     |
                              providers/ (optional)
                                     |
                                  core/ (C++17, no dependency)
```

- **core/**: the data model and every calculation. Standard C++17, no Qt, no file or network access.
- **providers/**: where data comes from (a dataset given by a host, sidecars, EXIF, a local
  library). Each one is optional and depends only on the core.
- **api/**: the typed C++ interface, the C API and the JSON messages, all calling one dispatcher.
- **cli/** and **app/**: clients of the api. `app/` is the only place that may use Qt, and it
  computes nothing.

Dependencies point downward only. The CI builds and tests the engine without Qt installed and
fails if a Qt include appears outside `app/`.

## Sidecars

The engine is not tied to one software. A sidecar reader is a provider that turns one format into the
common fields (rating, rejected, edited, picked, color labels, keywords, the software that wrote it), and
the engine merges the providers field by field, in the order the user chooses. The readers planned first
are the ones morfPhoto already has, so the results stay comparable: darktable, generic XMP (the format
used by most catalogs and RAW developers), DxO PhotoLab, Lightcraft, and XMP embedded in the image file; RawTherapee (`.pp3`) and ART (`.arp`) were added after them.
Another format is added as one more provider, without touching the calculations, once a real file exists to
read it from. Nothing in the engine names a particular software outside its provider.

The libraries some programs keep in a database (digiKam, darktable, Lightroom Classic) are providers too. Their readers live
in the SQLite provider (`providers/sqlite`): each opens the base read only, loads it once, and hands the indexing pass what it
says of a photo, in the same shape as a sidecar read. Reading a base of another program never goes further than that.

## Languages

The application is bilingual (English and French) and open to more languages. The engine never returns a
sentence to read: it returns neutral keys (`true`, `8`, `xmp`) and numbers, and the interface
translates them. Texts live in translation files, one per language, so adding a language means adding a
file, not changing code (Qt translation catalogs, `.ts`). The same holds for any host: it shows the keys in
its own language. English is the source language of the texts.

## Status

`core/` holds the value type with three states, the columnar `Dataset`, the date parsing and the calculations (filter, count, histogram, measures, cross tabulation, group summary). `api/` is the public interface (typed `Engine`, JSON dispatcher, C interface) and `cli/` the command line, a client of the dispatcher. `providers/json-dataset` reads the JSON dataset of morfPhoto. `providers/sidecars` reads the sidecars of photo software and merges them (see [SIDECARS.md](SIDECARS.md)). `third_party/` holds the vendored JSON parser. The other folders are added when their milestone starts.
