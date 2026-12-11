import json, sys, collections
q = [json.loads(l) for l in open(sys.argv[1], encoding='utf-8')]
s = [json.loads(l) for l in open(sys.argv[2], encoding='utf-8')]
print("images:", len(q), len(s))
qm = {x["image"]: x for x in q}; sm = {x["image"]: x for x in s}
print("only qt:", len(set(qm)-set(sm)), "only sillage:", len(set(sm)-set(qm)))
diffs = collections.Counter(); samples = {}
def norm(v):
    if isinstance(v, float): return round(v, 9)
    if isinstance(v, list): return [norm(x) for x in v]
    if isinstance(v, dict): return {k: norm(x) for k, x in v.items()}
    return v
for k in sorted(set(qm) & set(sm)):
    a, b = norm(qm[k]), norm(sm[k])
    if a == b: continue
    for f in ("sidecars", "main", "gps"):
        if a[f] != b[f]: diffs[f] += 1; samples.setdefault(f, (k, a[f], b[f]))
    va, vb = a["versions"], b["versions"]
    if len(va) != len(vb): diffs["version-count"] += 1; samples.setdefault("version-count", (k, len(va), len(vb)))
    for x, y in zip(va, vb):
        for f in x:
            if x[f] != y.get(f): diffs["v." + f] += 1; samples.setdefault("v." + f, (k, x[f], y.get(f)))
print("differing fields:", dict(diffs))
for f, (k, x, y) in samples.items():
    print(" -", f, "|", k, "| qt:", json.dumps(x, ensure_ascii=False)[:160], "| sillage:", json.dumps(y, ensure_ascii=False)[:160])
print("IDENTICAL" if not diffs and not (set(qm) ^ set(sm)) else "DIFFERENT")
