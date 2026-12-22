# SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
# The same C interface from Python, with the standard library only.
# Run: python 10_python.py path/to/libsillage_c.so (or .dll, .dylib) data/photos.json
import ctypes
import json
import os
import sys

library = os.path.abspath(sys.argv[1])
if hasattr(os, "add_dll_directory"):  # Windows: the folder of the DLL
    os.add_dll_directory(os.path.dirname(library))
lib = ctypes.CDLL(library)
lib.sillage_create.restype = ctypes.c_void_p
lib.sillage_create.argtypes = [ctypes.c_char_p]
lib.sillage_call.restype = ctypes.c_void_p  # not c_char_p: the pointer must be given back to be freed
lib.sillage_call.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.sillage_free_string.argtypes = [ctypes.c_void_p]
lib.sillage_destroy.argtypes = [ctypes.c_void_p]

engine = lib.sillage_create(None)


def call(op, **fields):
    pointer = lib.sillage_call(engine, json.dumps({"v": 1, "op": op, **fields}).encode())
    answer = json.loads(ctypes.string_at(pointer))
    lib.sillage_free_string(pointer)
    if not answer["ok"]:
        raise RuntimeError(answer["error"]["message"])
    return answer["result"]


with open(sys.argv[2], encoding="utf-8") as f:
    call("load", dataset=json.load(f))
for row in call("histogram", dim="camera")["rows"]:
    print(row["key"], row["count"])
call_result = call("summary", query={"filters": {"year": [2024]}})
print(json.dumps(call_result, indent=2)[:300])
lib.sillage_destroy(engine)
