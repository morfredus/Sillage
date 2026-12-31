#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
"""Builds a made-up catalog for the screenshots of the help: no real photo, no real path, no real person.

The catalog is created by the program itself (an empty pass over an empty folder gives the current schema), then
filled with invented photos taken with invented cameras. The same seed always gives the same catalog.

    make-demo-catalog.py CATALOG --cli PATH_TO_sillage-cli
"""
import argparse
import json
import os
import random
import sqlite3
import subprocess
import sys
import tempfile

CAMERAS = [  # make, model, lens, focal range, weight
    ("Demo", "Alpha 1", "Demo 35mm F1.8", (35, 35), 5),
    ("Demo", "Alpha 1", "Demo 24-70mm F2.8", (24, 70), 4),
    ("Demo", "Beta Mark II", "Demo 85mm F1.4", (85, 85), 3),
    ("Demo", "Beta Mark II", "Demo 70-200mm F4", (70, 200), 2),
    ("Sample", "Pocket R", "Sample 18.3mm F2.8", (18, 18), 4),
]
# Picture styles, as the cameras name them: the demo makes invent their own.
STYLES = {"Alpha 1": ["Standard", "Neutral", "Vivid"], "Beta Mark II": ["Natural", "Portrait"], "Pocket R": ["Positive Film", "Bleach Bypass"]}
# The exposure mode as the EXIF standard numbers it: aperture priority is the habit of this made-up photographer.
PROGRAMS = [3, 3, 3, 3, 3, 1, 1, 4, 2]
KEYWORDS = ["street", "portrait", "landscape", "family", "travel", "night", "macro"]
SOURCES = ["xmp", "darktable", "dxo"]
# The practice drifts over the years, so the page that compares two periods has something to say: the first years favour the
# Alpha 1 and its prime, the last ones the Beta Mark II and its longer lenses, and more photos are edited.
WEIGHTS_BY_YEAR = {2022: [6, 1, 1, 0, 2], 2023: [5, 3, 2, 1, 3], 2024: [3, 3, 4, 2, 4], 2025: [1, 1, 6, 5, 4]}
FOLDERS = ["Photos/2022", "Photos/2023", "Photos/2024", "Photos/2025"]
# The context file of each year folder, as morfPhoto writes it: the key of the context, the subject and a motif.
CONTEXTS = {2022: ("VOYAGE", "PAYSAGE", "Coast"), 2023: ("FAMILLE", "PORTRAIT", "Garden"),
            2024: ("QUOTIDIEN", "RUE", "Market"), 2025: ("DECOUVERTE", "NATURE", "Forest")}



def sources_of(src, edited, rnd):
    """The sources of a version, as the merge writes them: who gave each field, who edited, who developed (darktable's library
    for some of the photos darktable's sidecar speaks of, a DxO sidecar always does)."""
    if not src:
        return {}
    out = {"rating": src, "keywords": src, "color_labels": src}
    program = "darktable" if src == "darktable" else src
    developed = []
    if src == "dxo":
        developed.append("dxo")
    if src in ("darktable", "xmp") and rnd.random() < 0.45:
        developed.append("darktable")
        out["developed"] = "darktable-db"
        out["developed_is"] = "yes"
    if edited:
        editors = [program]
        if "darktable" in developed and "darktable" not in editors:
            editors.append("darktable")
        out["edited"] = src
        out["edited_in"] = ",".join(editors)
    if developed:
        out["developed_in"] = ",".join(developed)
    return out

def af_of(model, rnd):
    """Where the AF area was, written as a Sony body writes it: mostly the centre, then the thirds, some anywhere. The compact
    records nothing, so the page shows a camera without a position."""
    if model == "Pocket R":
        return {}
    spot = rnd.choices(["centre", "third", "any"], [5, 4, 2])[0]
    if spot == "centre":
        x, y = 0.5, 0.5
    elif spot == "third":
        x, y = rnd.choice([0.33, 0.67]), rnd.choices([0.33, 0.5], [3, 2])[0]
    else:
        x, y = rnd.uniform(0.12, 0.88), rnd.uniform(0.15, 0.8)
    turned = rnd.random() < 0.25  # a vertical shot: the body keeps the point in the frame of its sensor
    return {"Orientation": 8 if turned else 1, "FocusLocation": "6000 4000 %d %d" % ((6000 * (1 - y), 4000 * x) if turned else (6000 * x, 4000 * y)),
            "FocusFrameSize": "600 500 257", "AFAreaMode": rnd.choice(["Single", "Single", "Single", "Zone", "Auto"])}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("catalog")
    ap.add_argument("--cli", required=True)
    ap.add_argument("--photos", type=int, default=1800)
    args = ap.parse_args()
    if os.path.exists(args.catalog):
        sys.exit("refusing to overwrite " + args.catalog)

    # The program creates the catalog: an empty folder is enough to get the whole schema.
    with tempfile.TemporaryDirectory() as empty:
        subprocess.run([args.cli, "index", args.catalog, "--root", empty], check=True, stdout=subprocess.DEVNULL)

    rnd = random.Random(2026)
    tools = random.Random(2028)  # apart as well: who developed and who edited a photo
    aim = random.Random(2029)    # apart too: where the AF area was
    crops = random.Random(2027)  # apart, so that adding the crops left every other value of the catalog as it was
    db = sqlite3.connect(args.catalog)
    now = "2026-12-01 10:00:00"
    db.execute("DELETE FROM folders")
    for i, name in enumerate(FOLDERS, 1):
        db.execute("INSERT INTO folders (id, path, root_path, label, recursive, enabled, added_at, last_scan_at)"
                   " VALUES (?,?,?,?,1,1,?,?)", (i, "D:/Photos/" + name.split("/")[1], "D:/Photos", name.split("/")[1], now, now))
    for year, (context, subject, motif) in CONTEXTS.items():
        db.execute("INSERT INTO folder_contexts (directory, schema, context, subject, motif, status, indexed_at) VALUES (?,2,?,?,?,'ok',?)",
                   ("D:/Photos/%d" % year, context, subject, motif, now))
    for n in range(args.photos):
        folder = rnd.randint(1, len(FOLDERS))
        year = 2021 + folder
        make, model, lens, (f0, f1), _ = rnd.choices(CAMERAS, WEIGHTS_BY_YEAR[year])[0]
        focal = float(rnd.choice([f0, f1, (f0 + f1) // 2]) if f0 != f1 else f0)
        taken = "%d-%02d-%02d %02d:%02d:%02d" % (year, rnd.randint(1, 12), rnd.randint(1, 28), rnd.randint(7, 21), rnd.randint(0, 59), rnd.randint(0, 59))
        iso = rnd.choice([100, 200, 400, 800, 1600, 3200])
        aperture = rnd.choice([1.4, 1.8, 2.8, 4.0, 5.6, 8.0])
        shutter_s = rnd.choice([1 / 1000, 1 / 500, 1 / 250, 1 / 125, 1 / 60, 1 / 30])
        raw_exif = json.dumps({"ExposureProgram": rnd.choice(PROGRAMS), "FilmMode": rnd.choice(STYLES[model]),
                               "ExposureCompensation": rnd.choice([0, 0, 0, 0, -0.33, -0.67, 0.33, 0.67]),
                               **af_of(model, aim)})
        rating = rnd.choice([0, 0, 0, 3, 4, 5])

        def insert_file(extension, file_type):
            name = "IMG_%04d.%s" % (n, extension.upper())
            return db.execute(
                "INSERT INTO files (folder_id, path, directory, filename, extension, file_type, size, mtime, state, exif_ok,"
                " first_seen_at, last_seen_at, last_indexed_at, taken_at, make, camera_model, lens, focal_length, focal_length_35mm,"
                " aperture, shutter_speed, shutter_speed_s, iso, rating, raw_exif)"
                " VALUES (?,?,?,?,?,?,1000000,1,'present',1,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                (folder, "D:/Photos/%d/%s" % (year, name), "D:/Photos/%d" % year, name, "." + extension, file_type, now, now, now, taken,
                 make, model, lens, focal, focal, aperture, "1/%d" % round(1 / shutter_s), shutter_s, iso, rating, raw_exif)).lastrowid

        fid = insert_file("arw", "raw")
        if rnd.random() < 0.4:  # a JPEG shot with the RAW: the same name in the same folder
            insert_file("jpg", "jpeg")
        edited = rnd.random() < 0.2 + 0.1 * (folder - 1)
        rejected = rnd.random() < 0.08
        src = rnd.choice(SOURCES) if (edited or rejected or rnd.random() < 0.3) else None
        vid = db.execute(
            "INSERT INTO library_versions (file_id, version, is_copy, rating, rejected, labels, edited, sources, picked)"
            " VALUES (?,0,0,?,?,0,?,?,?)",
            (fid, rnd.choice([None, 3, 4, 5]), int(rejected) if src else None, int(edited) if src else None,
             json.dumps(sources_of(src, edited, tools)), None)).lastrowid
        # Most of the photos a sidecar speaks of are cropped (it is a made-up photographer who crops a lot, so that the page shows the effect); the others are a known "no crop" (1 x 1). The share is of the frame, as the sidecars of
        # darktable or DxO give it. A photo no sidecar speaks of stays unknown (NULL).
        if src:
            if crops.random() < 0.7:
                width = crops.choice([0.9, 0.8, 0.7, 0.62, 0.5, 0.4])
                height = width if crops.random() < 0.6 else round(width * crops.choice([0.9, 0.84]), 3)
            else:
                width = height = 1.0
            db.execute("UPDATE library_versions SET crop_w = ?, crop_h = ?, crop_pixels = 0 WHERE id = ?", (width, height, vid))
        for k in rnd.sample(KEYWORDS, rnd.randint(0, 3)):
            db.execute("INSERT OR IGNORE INTO library_keywords (version_id, keyword) VALUES (?,?)", (vid, k))
        db.execute("INSERT INTO library_files (file_id, fingerprint, versions, main_source) VALUES (?,?,1,?)", (fid, "%016x" % n, src))
        if src:
            db.execute("INSERT INTO library_sidecars (file_id, name, source, readable) VALUES (?,?,?,?)",
                       (fid, "IMG_%04d.ARW.xmp" % n, src, 0 if rnd.random() < 0.02 else 1))
    db.commit()
    db.close()
    print("demo catalog:", args.catalog, args.photos, "photos")


if __name__ == "__main__":
    main()
