#!/usr/bin/env python3
"""EDA sederhana untuk dataset ML Silkroute (ml_training/data/dataset.csv).

Hanya memakai pustaka standar. matplotlib dipakai bila tersedia untuk
menyimpan beberapa grafik sederhana; bila tidak ada, analisis teks tetap jalan.

Contoh:
    python3 ml_training/eda.py
    python3 ml_training/eda.py --csv ml_training/data/dataset.csv
"""
from __future__ import annotations

import argparse
import collections
import csv
import math
import statistics
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_CSV = ROOT / "ml_training" / "data" / "dataset.csv"
DEFAULT_PLOTS = ROOT / "ml_training" / "eda_plots"

BOARD_COLS = ["w", "h", "layers", "nets", "seed"]
PARAM_COLS = ["maxIter", "viaCost", "bendCost", "histInc", "presInit",
              "presMult", "order", "orderSeed"]
FEATURE_COLS = ["feat_netCount", "feat_pinCount", "feat_avgPinsPerNet",
                "feat_avgHpwl", "feat_maxHpwl", "feat_pinDensity",
                "feat_longNetRatio"]
OUTCOME_COLS = ["ok", "verify", "completion", "routed", "total", "overused",
                "vias", "length", "iterations", "ms"]
KEY_COLS = ["nets", "w", "h", "maxIter", "viaCost", "bendCost", "histInc",
            "presMult"] + FEATURE_COLS


def load(path: Path) -> list[dict[str, str]]:
    with path.open(newline="") as f:
        return list(csv.DictReader(f))


def num(rows: list[dict[str, str]], key: str) -> list[float]:
    return [float(r[key]) for r in rows]


def mean(rows: list[dict[str, str]], key: str) -> float:
    vals = num(rows, key)
    return statistics.mean(vals) if vals else 0.0


def fmt(v: float) -> str:
    return f"{v:.3f}" if abs(v) < 10 else f"{v:.1f}"


def pearson(xs: list[float], ys: list[float]) -> float:
    n = min(len(xs), len(ys))
    if n < 2:
        return 0.0
    mx = sum(xs[:n]) / n
    my = sum(ys[:n]) / n
    sx = math.sqrt(sum((x - mx) ** 2 for x in xs[:n]))
    sy = math.sqrt(sum((y - my) ** 2 for y in ys[:n]))
    if sx < 1e-12 or sy < 1e-12:
        return 0.0
    return sum((xs[i] - mx) * (ys[i] - my) for i in range(n)) / (sx * sy)


def group_summary(rows: list[dict[str, str]], key: str) -> list[tuple[str, int, int, float, float]]:
    groups: dict[str, list[dict[str, str]]] = collections.defaultdict(list)
    for r in rows:
        groups[r[key]].append(r)
    out = []
    for k in sorted(groups, key=lambda s: float(s)):
        rs = groups[k]
        oks = sum(int(r["ok"]) for r in rs)
        out.append((k, len(rs), oks, mean(rs, "overused"), max(num(rs, "overused"))))
    return out


def print_group(rows: list[dict[str, str]], key: str, title: str) -> None:
    print(f"\n{title} ({key})")
    for k, n, oks, ov_mean, ov_max in group_summary(rows, key):
        print(f"  {k:>4}: n={n:3d}  ok={oks:3d} ({100.0 * oks / n:5.1f}%)"
              f"  overuse_mean={ov_mean:6.2f}  overuse_max={ov_max:5.0f}")


def print_constants(rows: list[dict[str, str]]) -> None:
    cols = list(rows[0].keys())
    const = [c for c in cols if len({r[c] for r in rows}) <= 1]
    print("\nKolom konstan (tidak informatif):")
    if not const:
        print("  (tidak ada)")
        return
    for c in const:
        print(f"  {c} = {rows[0][c]}")


def print_outcomes(rows: list[dict[str, str]]) -> None:
    n = len(rows)
    ok = sum(int(r["ok"]) for r in rows)
    ver = sum(int(r["verify"]) for r in rows)
    same = sum(1 for r in rows if r["ok"] == r["verify"])
    print("\nHasil routing:")
    print(f"  baris={n}  ok={ok} ({100.0 * ok / n:.1f}%)  verify={ver}"
          f"  ok==verify pada {same}/{n} baris")
    buckets = collections.Counter()
    for r in rows:
        ov = int(float(r["overused"]))
        if ov == 0:
            buckets["0"] += 1
        elif ov <= 5:
            buckets["1-5"] += 1
        elif ov <= 50:
            buckets["6-50"] += 1
        else:
            buckets[">50"] += 1
    print("  overuse:", ", ".join(f"{k}={buckets[k]}" for k in ["0", "1-5", "6-50", ">50"]))


def print_board_structure(rows: list[dict[str, str]]) -> None:
    key = ("w", "h", "nets", "seed")
    groups: dict[tuple[str, ...], list[dict[str, str]]] = collections.defaultdict(list)
    for r in rows:
        groups[tuple(r[k] for k in key)].append(r)
    counts = collections.Counter(len(v) for v in groups.values())
    print("\nStruktur data per board:")
    print(f"  konfigurasi board unik={len(groups)}  sebaran baris/config={dict(counts)}")
    feat_key = ("w", "h", "nets", "seed") + tuple(FEATURE_COLS)
    dup = len(rows) - len({tuple(r[k] for k in feat_key) for r in rows})
    print(f"  baris dengan fitur board identik={dup} / {len(rows)}"
          " (fitur berulang antar set parameter)")

    worst = []
    for k, rs in sorted(groups.items()):
        oks = sum(int(r["ok"]) for r in rs)
        if oks == 0:
            worst.append((k, len(rs), mean(rs, "overused"), max(num(rs, "overused"))))
    print("  board yang selalu gagal (ok=0):")
    if not worst:
        print("    (tidak ada)")
    for k, n, ovm, ovx in worst:
        print(f"    {k}: baris={n} overuse_mean={ovm:.1f} max={ovx:.0f}")


def print_correlations(rows: list[dict[str, str]]) -> None:
    print("\nKorelasi Pearson terhadap hasil (fitur & parameter):")
    for target in ["ok", "overused"]:
        ys = num(rows, target)
        scored = []
        for c in KEY_COLS:
            if c in rows[0]:
                scored.append((abs(pearson(num(rows, c), ys)), pearson(num(rows, c), ys), c))
        scored.sort(reverse=True)
        print(f"  vs {target}:")
        for _, r, c in scored[:8]:
            print(f"    {c:<20s} r={r:+.3f}")


def make_plots(rows: list[dict[str, str]], out_dir: Path) -> None:
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except Exception as exc:  # pragma: no cover
        print(f"\n[plot] matplotlib tidak tersedia, lewati grafik ({exc})")
        return

    out_dir.mkdir(parents=True, exist_ok=True)

    g = group_summary(rows, "nets")
    labels = [k for k, *_ in g]
    vals = [100.0 * oks / n for _, n, oks, *_ in g]
    plt.figure(figsize=(6, 3.5))
    bars = plt.bar(labels, vals, color="#c8963e")
    plt.ylabel("ok (%)")
    plt.xlabel("jumlah net")
    plt.title("Tingkat berhasil per jumlah net")
    plt.ylim(0, 105)
    for b, v in zip(bars, vals):
        plt.text(b.get_x() + b.get_width() / 2, v + 2, f"{v:.0f}%", ha="center")
    plt.tight_layout()
    plt.savefig(out_dir / "success_by_nets.png", dpi=120)
    plt.close()

    g = group_summary(rows, "maxIter")
    labels = [k for k, *_ in g]
    vals = [100.0 * oks / n for _, n, oks, *_ in g]
    plt.figure(figsize=(6, 3.5))
    bars = plt.bar(labels, vals, color="#5b8db8")
    plt.ylabel("ok (%)")
    plt.xlabel("maxIter")
    plt.title("Tingkat berhasil per maxIter")
    plt.ylim(0, 105)
    for b, v in zip(bars, vals):
        plt.text(b.get_x() + b.get_width() / 2, v + 2, f"{v:.0f}%", ha="center")
    plt.tight_layout()
    plt.savefig(out_dir / "success_by_maxiter.png", dpi=120)
    plt.close()

    vals = [math.log1p(float(r["overused"])) for r in rows]
    plt.figure(figsize=(6, 3.5))
    plt.hist(vals, bins=20, color="#b85b5b")
    plt.xlabel("log1p(overuse)")
    plt.ylabel("jumlah baris")
    plt.title("Sebaran overuse (log1p)")
    plt.tight_layout()
    plt.savefig(out_dir / "overuse_hist.png", dpi=120)
    plt.close()

    xs = [float(r["feat_pinDensity"]) for r in rows]
    ys = [float(r["overused"]) for r in rows]
    ok = [int(r["ok"]) for r in rows]
    plt.figure(figsize=(6, 3.5))
    plt.scatter([x for x, o in zip(xs, ok) if o], [y for y, o in zip(ys, ok) if o],
                s=14, c="#5aa06e", label="ok")
    plt.scatter([x for x, o in zip(xs, ok) if not o], [y for y, o in zip(ys, ok) if not o],
                s=14, c="#c0504d", label="gagal")
    plt.xlabel("feat_pinDensity")
    plt.ylabel("overuse")
    plt.title("Kepadatan pin vs overuse")
    plt.legend()
    plt.tight_layout()
    plt.savefig(out_dir / "density_vs_overuse.png", dpi=120)
    plt.close()

    print(f"\n[plot] grafik disimpan di {out_dir}")


def main() -> int:
    ap = argparse.ArgumentParser(description="EDA sederhana dataset ML Silkroute")
    ap.add_argument("--csv", default=str(DEFAULT_CSV))
    ap.add_argument("--plots", default=str(DEFAULT_PLOTS))
    args = ap.parse_args()

    path = Path(args.csv)
    if not path.is_file():
        raise SystemExit(f"dataset tidak ditemukan: {path}")

    rows = load(path)
    if not rows:
        raise SystemExit("dataset kosong")

    print(f"Dataset: {path}")
    print(f"  baris={len(rows)}  kolom={len(rows[0])}")
    print(f"  board={BOARD_COLS}")
    print(f"  parameter={PARAM_COLS}")
    print(f"  fitur={FEATURE_COLS}")
    print(f"  hasil={OUTCOME_COLS}")

    print_outcomes(rows)
    print_constants(rows)
    print_board_structure(rows)
    print_group(rows, "nets", "Tingkat berhasil")
    print_group(rows, "maxIter", "Tingkat berhasil")
    print_correlations(rows)
    make_plots(rows, Path(args.plots))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
