#!/usr/bin/env python3
"""Turn a raw Serial Monitor capture from sensor_data_collection.ino into a clean CSV
that is safe to upload to Edge Impulse.

What it does
  * drops '#' comment lines (the firmware's WARN lines), boot-ROM noise and blank lines
  * keeps exactly one header line: timestamp,temperature,humidity,illumination
  * drops malformed rows and rows outside the sensors' physical range
  * detects gaps in the timestamp column (a failed DHT22 read omits a row)
  * with --split-gaps, writes each gap-free stretch to its own file, timestamps restarted at 0,
    so no 2-sample model window ever spans a missing second

It never invents values: rows are only kept or dropped.

Usage
  python tools/clean_serial_log.py raw_log.txt -o normal_data_train.csv
  python tools/clean_serial_log.py raw_log.txt -o anomaly_train.csv --split-gaps
"""
import argparse
import sys
from pathlib import Path

HEADER = "timestamp,temperature,humidity,illumination"
LIMITS = {"temperature": (-40.0, 80.0), "humidity": (0.0, 100.0), "illumination": (0, 4095)}


def parse_row(line):
    """Return (ts, temp, hum, ldr) or None if the line is not a valid data row."""
    parts = line.split(",")
    if len(parts) != 4:
        return None
    try:
        ts, ldr = int(parts[0]), int(parts[3])
        temp, hum = float(parts[1]), float(parts[2])
    except ValueError:
        return None
    for name, value in (("temperature", temp), ("humidity", hum), ("illumination", ldr)):
        lo, hi = LIMITS[name]
        if not (lo <= value <= hi) or value != value:   # also rejects NaN
            return None
    return ts, temp, hum, ldr


def write_csv(path, rows, reindex):
    with open(path, "w", newline="") as f:
        f.write(HEADER + "\n")
        for i, (ts, t, h, l) in enumerate(rows):
            f.write(f"{i if reindex else ts},{t:.2f},{h:.2f},{l}\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("log", help="raw serial log text file")
    ap.add_argument("-o", "--output", required=True, help="output CSV path")
    ap.add_argument("--split-gaps", action="store_true",
                    help="write one file per gap-free stretch (<output>_part1.csv, ...)")
    args = ap.parse_args()

    rows, warns, malformed = [], 0, []
    for n, raw in enumerate(Path(args.log).read_text(errors="replace").splitlines(), 1):
        line = raw.strip()
        if not line or line == HEADER:
            continue
        if line.startswith("#"):
            warns += 1
            continue
        row = parse_row(line)
        if row is None:
            malformed.append(n)
        else:
            rows.append(row)

    # Split into gap-free stretches (timestamp must step by exactly 1).
    parts, gaps = [], 0
    for row in rows:
        if parts and row[0] == parts[-1][-1][0] + 1:
            parts[-1].append(row)
        else:
            if parts:
                gaps += 1
            parts.append([row])

    out = Path(args.output)
    if args.split_gaps and len(parts) > 1:
        for i, part in enumerate(parts, 1):
            p = out.with_name(f"{out.stem}_part{i}{out.suffix}")
            write_csv(p, part, reindex=True)
            print(f"wrote {p} ({len(part)} rows)")
    else:
        write_csv(out, rows, reindex=False)
        print(f"wrote {out} ({len(rows)} rows)")

    print(f"firmware warnings skipped : {warns}")
    print(f"malformed/out-of-range    : {len(malformed)}" + (f" (lines {malformed[:10]}{'...' if len(malformed) > 10 else ''})" if malformed else ""))
    print(f"timestamp gaps            : {gaps}")
    if gaps and not args.split_gaps:
        print("WARNING: gaps found. Re-run with --split-gaps so no model window spans a missing sample.",
              file=sys.stderr)


if __name__ == "__main__":
    main()
