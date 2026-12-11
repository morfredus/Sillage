# Folder walk differential check

Compares Sillage's folder walk with morfPhoto's original Qt scanner on a real library: the same files and
sidecars, with the same types, sizes and dates. Nothing from a library is stored here: both programs read the
folder given on the command line and print one JSON line per file; `cmp.py` compares the two outputs as sets
(the order of a walk is the file system's).

```
g++ -std=c++17 -O2 -o qtscan qtscan.cpp <morfPhoto>/src/PhotoScanner.cpp -I<morfPhoto>/include $(pkg-config --cflags --libs Qt6Core)
g++ -std=c++17 -O2 -o sillagescan sillagescan.cpp ../../providers/fs/src/scanner.cpp \
    -I../../providers/fs/include -I../../providers/sidecars/include -isystem ../../third_party/nlohmann-json/include
./qtscan <library> > q.jsonl ; ./sillagescan <library> > s.jsonl ; python cmp.py q.jsonl s.jsonl
```

The Qt side needs a morfPhoto checkout; it is a manual check, not part of the build or the CI.
