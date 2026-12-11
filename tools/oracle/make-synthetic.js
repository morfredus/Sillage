// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Writes the synthetic dataset used by the characterization test: invented cameras, lenses and
// keywords, a fixed seed, so the file never changes unless this script does. No real data.
// Usage: node tools/oracle/make-synthetic.js
const fs = require("fs");
const path = require("path");

// mulberry32: tiny seeded generator, same sequence on every machine.
function rng(seed) {
    return () => {
        seed |= 0; seed = (seed + 0x6D2B79F5) | 0;
        let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
        t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
        return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
}
const rand = rng(20261211);
const pick = (a) => a[Math.floor(rand() * a.length)];
const chance = (p) => rand() < p;
const orNull = (p, v) => (chance(p) ? null : v);

const N = 600;
const cameras = ["Cam A", "Cam B", "Cam C", "Cam D"];
// Which years each camera was used: the practice changes over time, which the analyses must show.
const camYears = [[2014, 2018], [2016, 2021], [2020, 2023], [2015, 2023]];
const lenses = ["Zoom 24-70", "Prime 35", "Prime 50", "Tele 70-200", "Wide 16", "Phone main"];
const camLenses = [[0, 1, 2], [0, 1, 3], [1, 2, 3, 4], [5]];
const fileTypes = ["jpeg", "raw", "tiff"];
const contexts = ["TRAVEL", "FREE", "FAMILY"];
const subjects = ["ANIMALS", "LANDSCAPE", "PEOPLE", "STREET"];
const sources = ["darktable", "xmp", "dxo", "lightcraft", "file"];
const labels = ["red", "yellow", "green", "blue", "purple"];
const keywords = ["People | Alice", "People | Bruno", "Places | Coast", "Places | City",
    "Nature | Birds", "Nature | Trees", "Event | Wedding", "Event | Trip", "Bw", "Night", "Macro", "Repro"];
const focals = [14, 16, 18, 20, 24, 28, 35, 40, 50, 60, 70, 85, 100, 135, 200, 300, 31, 64, 120];
const apertures = [1.4, 1.8, 2, 2.8, 4, 5.6, 8, 11, 16, 22, 3.5, 6.3];
const isos = [64, 100, 125, 200, 400, 800, 1600, 3200, 6400, 12800, 25600];
const shutters = [1 / 8000, 1 / 4000, 1 / 2000, 1 / 1000, 1 / 500, 1 / 250, 1 / 125, 1 / 60, 1 / 30, 1 / 8, 0.5, 2, 30];
const folders = { 0: "/lib/2014-2016", 1: "/lib/2017-2019", 2: "/lib/2020", 3: "/lib/2021-2022", 4: "/lib/2023" };

const cols = {};
for (const k of ["taken_at", "camera", "lens", "file_type", "focal_length", "aperture", "iso",
    "shutter_speed_s", "folder_id", "context", "subject", "rating", "rejected", "edited",
    "edited_any", "picked", "versions", "color_labels", "source", "keywords"]) cols[k] = [];

for (let i = 0; i < N; i++) {
    const year = 2014 + Math.floor(rand() * 10);
    const usable = cameras.map((_, c) => c).filter((c) => year >= camYears[c][0] && year <= camYears[c][1]);
    const cam = pick(usable);
    const lens = pick(camLenses[cam]);
    const mm = String(1 + Math.floor(rand() * 12)).padStart(2, "0");
    const dd = String(1 + Math.floor(rand() * 28)).padStart(2, "0");
    const hh = String(Math.floor(rand() * 24)).padStart(2, "0");
    cols.taken_at.push(orNull(0.04, `${year}-${mm}-${dd} ${hh}:30:00`));
    cols.camera.push(orNull(0.03, cam));
    cols.lens.push(orNull(0.03, lens));
    cols.file_type.push(pick(fileTypes));
    cols.focal_length.push(orNull(0.05, pick(focals)));
    cols.aperture.push(orNull(0.05, pick(apertures)));
    cols.iso.push(orNull(0.05, pick(isos)));
    cols.shutter_speed_s.push(orNull(0.05, pick(shutters)));
    cols.folder_id.push(year <= 2016 ? 0 : year <= 2019 ? 1 : year === 2020 ? 2 : year <= 2022 ? 3 : 4);
    cols.context.push(orNull(0.1, pick(contexts)));
    cols.subject.push(orNull(0.1, pick(subjects)));
    const edited = chance(0.35);
    cols.rating.push(orNull(0.2, Math.floor(rand() * 6)));
    cols.rejected.push(orNull(0.1, chance(0.08)));
    cols.edited.push(orNull(0.1, edited));
    cols.edited_any.push(orNull(0.1, edited || chance(0.05)));
    cols.picked.push(orNull(0.1, chance(0.12)));
    cols.versions.push(orNull(0.05, Math.floor(rand() * 4)));
    cols.color_labels.push(orNull(0.1, chance(0.3) ? [pick(labels)] : []));
    cols.source.push(pick(sources));
    const kw = [];
    const n = Math.floor(rand() * 4);
    for (let j = 0; j < n; j++) { const w = pick(keywords); if (!kw.includes(w)) kw.push(w); }
    cols.keywords.push(orNull(0.05, kw));
}

// Dictionary columns hold the index of the text in their dictionary.
const dict = (list, col) => { cols[col] = cols[col].map((v) => (v === null ? null : list.indexOf(v))); };
dict(fileTypes, "file_type"); dict(contexts, "context"); dict(subjects, "subject"); dict(sources, "source");
cols.keywords = cols.keywords.map((a) => (a === null ? null : a.map((w) => keywords.indexOf(w))));
cols.color_labels = cols.color_labels.map((a) => (a === null ? null : a.map((w) => labels.indexOf(w))));

const out = {
    count: N,
    dictionaries: { camera: cameras, lens: lenses, file_type: fileTypes, context: contexts,
        subject: subjects, source: sources, keyword: keywords, color_label: labels },
    folders,
    columns: cols,
};
const dest = path.join(__dirname, "..", "..", "tests", "characterization", "synthetic-dataset.json");
fs.writeFileSync(dest, JSON.stringify(out) + "\n");
console.log("wrote", dest, N, "rows");
