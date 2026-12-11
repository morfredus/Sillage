# ExifTool differential check

Compares sillage's ExifTool provider (reading of the answer, embedded XMP) with morfPhoto's original Qt
code. No data is stored here: ExifTool is run by hand on a folder of images, its answers are written one per
line as `[ {...} ]`, and both programs map them.

```
./sillmap x args                # prints the arguments sillage sends; they must equal morfPhoto's list
exiftool -@ args.txt -r -ext jpg -ext dng <folder> > raw.json      # args.txt = those arguments, one per line
python -c "import json; [print(json.dumps([o])) for o in json.load(open('raw.json'))]" > lines.jsonl
./qtmap lines.jsonl > q.jsonl ; ./sillmap lines.jsonl > s.jsonl ; python cmp.py q.jsonl s.jsonl
```

Build `qtmap` with morfPhoto's `ExifExtractor.cpp` and `LibraryMetadata.cpp` and Qt6 Core, and `sillmap` with
`providers/exiftool/src/exiftool.cpp`, `providers/sidecars/src/*.cpp` and the core sources (see
`tools/sidecar-diff/README.md` for the include paths). Manual check, not part of the build or the CI.
