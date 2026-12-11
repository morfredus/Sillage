// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Computes the expected results ("golden" file) with the ORIGINAL JavaScript of the Photo page of
// morfAnalytics, run unchanged on the synthetic dataset. That code is not copied into this
// repository: it is read from a checkout given on the command line, and only the numbers are kept.
//
// Usage: node tools/oracle/run-oracle.js <path to morfAnalytics PhotoPage.cpp>
// Writes tests/characterization/golden.json. Run it again only when the page changes on purpose.
const fs = require("fs");
const path = require("path");
const vm = require("vm");

const pagePath = process.argv[2];
if (!pagePath) { console.error("usage: node run-oracle.js <PhotoPage.cpp>"); process.exit(2); }
const dir = path.join(__dirname, "..", "..", "tests", "characterization");
const cases = JSON.parse(fs.readFileSync(path.join(dir, "cases.json"), "utf8"));
const dataset = JSON.parse(fs.readFileSync(path.join(dir, "synthetic-dataset.json"), "utf8"));
// The engine reads a rating of 0 as "not rated", that is absent. The page counts it as a rating, so the same
// rule is applied to the data it is given: this is the one deliberate difference between the two.
dataset.columns.rating = dataset.columns.rating.map((v) => (v === 0 ? null : v));
const source = fs.readFileSync(pagePath, "utf8");

// --- Pulling named declarations out of the page source -------------------------------------------
// A tiny scanner: finds "function NAME" or "const/let NAME" and reads to the end of the statement,
// skipping strings, comments and regular expression literals.
function statementEnd(text, from, isFunction) {
    let depth = 0, seenBrace = false, i = from;
    const regexOk = (p) => { let j = p - 1; while (j >= 0 && /\s/.test(text[j])) j--; return j < 0 || "(,=:[!&|?{};".includes(text[j]); };
    for (; i < text.length; i++) {
        const c = text[i], d = text[i + 1];
        if (c === "/" && d === "/") { i = text.indexOf("\n", i); if (i < 0) break; continue; }
        if (c === "/" && d === "*") { i = text.indexOf("*/", i) + 1; continue; }
        if (c === '"' || c === "'" || c === "`") {
            for (i++; i < text.length && text[i] !== c; i++) if (text[i] === "\\") i++;
            continue;
        }
        if (c === "/" && regexOk(i)) {
            let inClass = false;
            for (i++; i < text.length; i++) {
                if (text[i] === "\\") { i++; continue; }
                if (text[i] === "[") inClass = true; else if (text[i] === "]") inClass = false;
                else if (text[i] === "/" && !inClass) break;
            }
            continue;
        }
        if ("([{".includes(c)) { depth++; if (c === "{") seenBrace = true; }
        else if (")]}".includes(c)) { depth--; if (isFunction && depth === 0 && seenBrace && c === "}") return i + 1; }
        else if (c === ";" && depth === 0 && !isFunction) return i + 1;
    }
    throw new Error("statement end not found");
}
function declaration(name) {
    const re = new RegExp("^(function\\s+" + name + "\\s*\\(|(?:const|let|var)\\s+" + name + "\\s*=)", "m");
    const m = re.exec(source);
    if (!m) return null;
    return source.slice(m.index, statementEnd(source, m.index, m[1].startsWith("function")));
}

// --- Running the page code with the declarations it needs, found by trial ------------------------
const stubs = {
    console, Intl, JSON, Set, Map, Math, Array, Object, Number, String, isNaN, parseInt, parseFloat,
    localStorage: { getItem: () => null, setItem() {} },
    document: { querySelector: () => null, getElementById: () => null },
    placeLab: (k) => String(k), computePlaces() {},
};
const wanted = ["decode", "buildDims", "emptyFilters", "filteredWith", "countCat", "histoRows",
    "bucketLabel", "orderLabels", "libStats", "topFocals", "median", "values"];
const have = new Set(wanted);
let api = null;
for (let round = 0; round < 80 && !api; round++) {
    // Same order as in the page: a constant may be built from an earlier one.
    const code = [...have].map((n) => [source.indexOf(declaration(n) || "\u0000"), declaration(n)])
        .filter((x) => x[1]).sort((a, b) => a[0] - b[0]).map((x) => x[1]).join("\n");
    const ctx = vm.createContext({ ...stubs });
    try {
        vm.runInContext("let D=null; let DIMS={};\n" + code + `
;this.__api={decode,buildDims,emptyFilters,filteredWith,countCat,histoRows,bucketLabel,libStats,topFocals,median,values,
setD:(d)=>{D=d},get D(){return D},get DIMS(){return DIMS}};`, ctx);
        api = ctx.__api;
        // Exercise everything once: a missing name only shows up when a function runs.
        const buckets = cases.focal_buckets.map((b) => ({ min: b[0], max: b[1], label: b[2] }));
        api.setD(api.decode({ dataset, focal_buckets: buckets })); api.buildDims();
        const all = api.filteredWith(api.emptyFilters());
        for (const d of ["cam", "lens", "type", "folder", "ctx", "subj", "year", "month", "rate", "rej", "pick", "edit", "src", "lbl", "kw"]) api.countCat(all, d);
        for (const d of ["focal", "aperture", "iso", "shutter"]) api.histoRows(all, d);
        // A filter that sets every knob, so each helper a filter needs is pulled in.
        const f = api.emptyFilters();
        for (const k of ["focal", "aperture", "iso", "shutter"]) f[k] = [[0, 1e9, "x"]];
        f.period.from = 2000; f.period.to = 2100; f.camExcl = new Set(["none"]); f.camOwned = new Set(["none"]);
        api.filteredWith(f);
        // A filter row stops at its first failing dimension: one dimension at a time reaches all.
        for (const k of ["cam", "lens", "type", "folder", "ctx", "subj", "year", "month", "rate", "rej", "pick", "edit", "src", "lbl", "kw"]) {
            const g = api.emptyFilters(); g[k] = new Set([0]); api.filteredWith(g);
        }
        api.libStats(all); api.topFocals(all, 3);
        for (const d of new Set(cases.matrices.pairs.flat())) api.bucketLabel(d, 0);
    } catch (e) {
        api = null;
        const m = /(\w+) is not defined/.exec(e.message);
        if (!m || have.has(m[1]) || !declaration(m[1])) { console.error("cannot resolve:", e.message); process.exit(1); }
        have.add(m[1]);
    }
}
if (!api) { console.error("too many rounds"); process.exit(1); }
console.log("page declarations used:", [...have].sort().join(", "));

// --- The computations (same shapes the C++ test builds) -------------------------------------------
const A = api, D = A.D, DIMS = A.DIMS;
const CAT = ["cam", "lens", "type", "folder", "ctx", "subj", "year", "month", "rate", "rej", "pick", "edit", "src", "lbl", "kw"];
const NUM = ["focal", "aperture", "iso", "shutter"];
const dictName = { cam: "camera", lens: "lens", type: "file_type", ctx: "context", subj: "subject", src: "source", lbl: "color_label", kw: "keyword" };
function keysFor(dim, labels) {
    return labels.map((l) => {
        if (["year", "month", "rate"].includes(dim)) return +l;
        if (["rej", "pick", "edit"].includes(dim)) return l === "true" ? 1 : 0;
        if (dim === "folder") { for (const k in D.folders) if (D.folders[k] === l) return +k; return -1; }
        return (D.dict[dictName[dim]] || []).indexOf(l);
    });
}
function filterOf(sc) {
    const F = A.emptyFilters();
    for (const [dim, labels] of Object.entries(sc.cat || {})) F[dim] = new Set(keysFor(dim, labels));
    for (const [dim, rs] of Object.entries(sc.ranges || {})) F[dim] = rs.map((r) => [r[0], r[1], r[2]]);
    if (sc.from !== undefined) F.period.from = sc.from;
    if (sc.to !== undefined) F.period.to = sc.to;
    if (sc.excl) F.camExcl = new Set(sc.excl);
    if (sc.owned) F.camOwned = new Set(sc.owned);
    if (sc.lens) F.lens = new Set([D.dict.lens.indexOf(sc.lens)]);
    return F;
}
// The page shows French display labels ("retouchée", "août", "4 ★"); the engine returns neutral
// keys ("true", "8", "4") and leaves the wording to the interface. The golden file stores the
// neutral key, found by asking the page for the label of every possible key and inverting.
function neutralKey(dim, k) {
    if (["year", "month", "rate"].includes(dim)) return String(k);
    if (["rej", "pick", "edit"].includes(dim)) return k ? "true" : "false";
    if (dim === "folder") return D.folders[k];
    return (D.dict[dictName[dim]] || [])[k];
}
function candidateKeys(dim) {
    if (dim === "year") return Array.from({ length: 201 }, (_, i) => 1900 + i);
    if (dim === "month") return Array.from({ length: 12 }, (_, i) => i + 1);
    if (dim === "rate") return Array.from({ length: 11 }, (_, i) => i);
    if (["rej", "pick", "edit"].includes(dim)) return [0, 1];
    if (dim === "folder") return Object.keys(D.folders).map(Number);
    return (D.dict[dictName[dim]] || []).map((_, i) => i);
}
const inverse = {};
for (const dim of ["cam", "lens", "type", "folder", "ctx", "subj", "year", "month", "rate", "rej", "pick", "edit", "src", "lbl", "kw"]) {
    inverse[dim] = new Map(candidateKeys(dim).map((k) => [DIMS[dim].lab(k), neutralKey(dim, k)]));
}
// Range dimensions already use the same bucket labels in the engine.
const neutral = (dim, label) => (inverse[dim] ? (inverse[dim].has(label) ? inverse[dim].get(label) : label) : label);

const golden = { scenarios: {}, matrix: {}, summary: {} };
for (const sc of cases.scenarios) {
    const idx = A.filteredWith(filterOf(sc));
    const r = { selected: idx.length, cat: {}, hist: {} };
    for (const dim of CAT) { const c = A.countCat(idx, dim); const m = {}; c.rows.forEach((x) => { m[neutral(dim, x.label)] = x.count; }); r.cat[dim] = { known: c.known, rows: m }; }
    for (const dim of NUM) { const c = A.histoRows(idx, dim); const m = {}; c.rows.forEach((x) => { m[x.label] = x.count; }); r.hist[dim] = { known: c.known, rows: m }; }
    golden.scenarios[sc.name] = r;
}
const COL = { count: null, medfocal: "focal_length", medaperture: "aperture", mediso: "iso", medshutter: "shutter_speed_s", avgrate: "rating", edrate: "edited_any" };
function stat(arr, m) {
    if (m === "count") return arr.length;
    const v = A.values(arr, COL[m]); if (!v.length) return null;
    if (m === "avgrate") return v.reduce((a, b) => a + b, 0) / v.length;
    if (m === "edrate") return v.filter((x) => x).length / v.length;
    return A.median(v);
}
const everything = A.filteredWith(A.emptyFilters());
for (const [r, c] of cases.matrices.pairs) for (const m of cases.matrices.measures) {
    const rowSet = new Set(), colSet = new Set(), cell = new Map(); let classified = 0;
    for (const i of everything) {
        const rl = A.bucketLabel(r, i), cl = A.bucketLabel(c, i); if (rl === null || cl === null) continue;
        classified++; rowSet.add(rl); colSet.add(cl);
        const k = neutral(r, rl) + "\u0001" + neutral(c, cl); let a = cell.get(k); if (!a) { a = []; cell.set(k, a); } a.push(i);
    }
    const cells = {}; for (const [k, a] of cell) cells[k] = { n: a.length, v: stat(a, m) };
    golden.matrix[r + "|" + c + "|" + m] = { classified, rows: rowSet.size, cols: colSet.size, cells };
}
for (const [name, g] of Object.entries(cases.groups)) {
    const idx = A.filteredWith(filterOf(g));
    const f = A.values(idx, "focal_length"), a = A.values(idx, "aperture"), s = A.values(idx, "iso"), sh = A.values(idx, "shutter_speed_s");
    const L = A.libStats(idx);
    golden.summary[name] = {
        n: idx.length, mf: f.length ? A.median(f) : null, ma: a.length ? A.median(a) : null,
        mi: s.length ? A.median(s) : null, ms: sh.length ? A.median(sh) : null,
        avg: L.avg, rated: L.rated, ed: L.edK ? L.ed / L.edK : null, edK: L.edK,
        rej: L.rejK ? L.rej / L.rejK : null, rejK: L.rejK, pick: L.pickK ? L.pick / L.pickK : null, pickK: L.pickK,
        kw: L.kwK ? L.kwN / L.kwK : null, kwK: L.kwK,
        tf: A.topFocals(idx, 3).map((x) => [x.label, x.count]),
        tl: A.countCat(idx, "lens").rows.slice(0, 3).map((x) => [x.label, x.count]),
        tk: A.countCat(idx, "kw").rows.slice(0, 3).map((x) => [x.label, x.count]),
        // Every label with its count: two labels with the same count come in an arbitrary order
        // in the page (order of first appearance), so the test checks ranks and counts, not ties.
        tfAll: Object.fromEntries(A.topFocals(idx, 1e9).map((x) => [x.label, x.count])),
        tlAll: Object.fromEntries(A.countCat(idx, "lens").rows.map((x) => [x.label, x.count])),
        tkAll: Object.fromEntries(A.countCat(idx, "kw").rows.map((x) => [x.label, x.count])),
    };
}
fs.writeFileSync(path.join(dir, "golden.json"), JSON.stringify(golden) + "\n");
console.log("golden:", Object.keys(golden.scenarios).length, "scenarios,", Object.keys(golden.matrix).length, "matrices,", Object.keys(golden.summary).length, "groups");
