"""Compares the two scanners' outputs as sets: the order of a walk is the file system's, not a rule."""
import json
import sys


def load(path):
    head, rows = None, set()
    for line in open(path, encoding="utf-8"):
        line = line.strip()
        if not line:
            continue
        o = json.loads(line)
        if "completed" in o:
            head = o["completed"]
        else:
            rows.add(json.dumps(o, sort_keys=True))
    return head, rows


qh, q = load(sys.argv[1])
sh, s = load(sys.argv[2])
print("completed: qt=%s sillage=%s | rows: qt=%d sillage=%d" % (qh, sh, len(q), len(s)))
only_q, only_s = sorted(q - s), sorted(s - q)
for label, rows in (("only in qt", only_q), ("only in sillage", only_s)):
    for r in rows[:10]:
        print(label, r)
print("IDENTICAL" if not only_q and not only_s and qh == sh else "DIFFERENT (%d, %d)" % (len(only_q), len(only_s)))
