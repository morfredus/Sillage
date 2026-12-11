# Sidecar differential check

Compares sillage's sidecar readers with morfPhoto's original Qt reader on a real library. Nothing from a
library is stored here: both programs read the folder given on the command line and print one JSON line per
image; `cmp.py` compares the two outputs.

```
g++ -std=c++17 -O2 -o qtdump qtdump.cpp <morfPhoto>/src/LibraryMetadata.cpp -I<morfPhoto>/include $(pkg-config --cflags --libs Qt6Core)
g++ -std=c++17 -O2 -o sillagedump sillagedump.cpp ../../providers/sidecars/src/*.cpp ../../core/src/dataset.cpp ../../core/src/datetime.cpp \
    -I../../providers/sidecars/include -I../../providers/sidecars/src -I../../core/include -isystem ../../third_party/nlohmann-json/include
./qtdump <library> > q.jsonl ; ./sillagedump <library> > s.jsonl ; python cmp.py q.jsonl s.jsonl
```

The Qt side needs a morfPhoto checkout; it is a manual check, not part of the build or the CI.
