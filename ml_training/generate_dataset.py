#!/usr/bin/env python3
"""Buat dataset ML untuk Silkroute.

Menyapu ukuran board, jumlah net, seed, dan beberapa kombinasi RouterParams,
memanggil `silkroute_cli --json --features`, lalu menulis CSV berisi fitur
board + parameter router + metrik hasil. Hanya memakai library standar.

Contoh:
    python3 ml_training/generate_dataset.py --rows 300
    python3 ml_training/generate_dataset.py --rows 300 --cli build/silkroute_cli
"""
import argparse
import csv
import json
import os
import subprocess
import sys

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SIZES = [(40, 30), (60, 40), (70, 50), (80, 50)]
NET_COUNTS = [20, 40, 60]
SEEDS = [1, 2, 3]

BASE = {"maxIter": 40, "viaCost": 6.0, "bendCost": 1.0,
        "histInc": 0.6, "presInit": 0.5, "presMult": 1.5}


def _params(**overrides):
    p = dict(BASE)
    p.update(overrides)
    return p


PARAM_SETS = [
    _params(maxIter=8),
    _params(maxIter=15),
    _params(maxIter=25),
    _params(maxIter=40),
    _params(maxIter=25, viaCost=3.0),
    _params(maxIter=25, viaCost=12.0),
    _params(maxIter=25, bendCost=0.0),
    _params(maxIter=25, bendCost=2.0),
    _params(maxIter=25, histInc=1.2, presMult=2.0),
]

FEATURE_KEYS = [
    "w", "h", "layers", "netCount", "pinCount", "avgPinsPerNet",
    "avgHpwl", "maxHpwl", "pinDensity", "longNetRatio",
]

HEADER = [
    "w", "h", "nets", "seed", "layers",
    "maxIter", "viaCost", "bendCost", "histInc", "presInit", "presMult",
    "order", "orderSeed",
] + ["feat_" + k for k in FEATURE_KEYS] + [
    "ok", "verify", "completion", "routed", "total", "overused",
    "vias", "length", "iterations", "ms",
]


def run_cli(cli, w, h, nets, seed, params):
    cmd = [
        cli, "--json", "--features",
        "--w", str(w), "--h", str(h), "--nets", str(nets), "--seed", str(seed),
        "--maxIter", str(params["maxIter"]),
        "--viaCost", str(params["viaCost"]),
        "--bendCost", str(params["bendCost"]),
        "--histInc", str(params["histInc"]),
        "--presInit", str(params["presInit"]),
        "--presMult", str(params["presMult"]),
    ]
    proc = subprocess.run(cmd, capture_output=True, text=True, timeout=180)
    out = proc.stdout.strip()
    if not out:
        raise RuntimeError(
            "CLI tanpa keluaran (exit %d): %s\n%s"
            % (proc.returncode, " ".join(cmd), proc.stderr.strip())
        )
    return json.loads(out.splitlines()[-1])


def flatten(data, w, h, nets, seed, params):
    feat = data["features"]
    row = {
        "w": w, "h": h, "nets": nets, "seed": seed, "layers": feat["layers"],
        "maxIter": params["maxIter"], "viaCost": params["viaCost"],
        "bendCost": params["bendCost"], "histInc": params["histInc"],
        "presInit": params["presInit"], "presMult": params["presMult"],
        "order": data["order"], "orderSeed": data["orderSeed"],
    }
    for k in FEATURE_KEYS:
        row["feat_" + k] = feat[k]
    row.update({
        "ok": 1 if data["ok"] else 0,
        "verify": 1 if data["verify"] else 0,
        "completion": data["completion"],
        "routed": data["routed"],
        "total": data["total"],
        "overused": data["overused"],
        "vias": data["vias"],
        "length": data["length"],
        "iterations": data["iterations"],
        "ms": data["ms"],
    })
    return row


def main():
    ap = argparse.ArgumentParser(description="Buat dataset ML Silkroute (CSV).")
    ap.add_argument("--rows", type=int, default=300, help="jumlah baris yang diinginkan")
    ap.add_argument("--cli", default=os.path.join(REPO_ROOT, "build", "silkroute_cli"))
    ap.add_argument("--out", default=os.path.join(REPO_ROOT, "ml_training", "data", "dataset.csv"))
    args = ap.parse_args()

    if not os.path.isfile(args.cli):
        sys.exit("CLI tidak ditemukan: %s\nBuild dulu: ./run.sh build" % args.cli)
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)

    configs = [(w, h, n, s) for (w, h) in SIZES for n in NET_COUNTS for s in SEEDS]
    rows = []
    for (w, h, n, s) in configs:
        for params in PARAM_SETS:
            if len(rows) >= args.rows:
                break
            rows.append(flatten(run_cli(args.cli, w, h, n, s, params), w, h, n, s, params))
            if len(rows) % 25 == 0:
                print("  %d baris..." % len(rows), file=sys.stderr)
        if len(rows) >= args.rows:
            break

    for i, row in enumerate(rows):
        for k in HEADER:
            if row.get(k) in (None, ""):
                raise RuntimeError("nilai kosong di baris %d kolom %s" % (i, k))

    with open(args.out, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=HEADER)
        writer.writeheader()
        writer.writerows(rows)

    print("OK: %d baris -> %s" % (len(rows), args.out))
    if len(rows) < args.rows:
        print("PERINGATAN: hanya %d baris (diminta %d)" % (len(rows), args.rows),
              file=sys.stderr)


if __name__ == "__main__":
    main()
