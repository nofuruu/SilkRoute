#!/usr/bin/env python3
"""Tuning RouterParams dengan Optuna (fallback: random search).

Objective memanggil `silkroute_cli --json` pada set board TUNING (seed 100-an,
berbeda dari 5 benchmark baku). Hasil tidak valid (verify gagal / ada net gagal /
overuse > 0) dihukum jauh lebih berat daripada panjang/via/waktu.

Pemakaian:
    python3 ml_training/tune.py --trials 100
    python3 ml_training/tune.py --trials 20 --cli build/silkroute_cli

Jika Optuna tidak tersedia tetapi ada `.venv/` di `ml_training/`, skrip akan
menjalankan ulang dirinya dengan interpreter venv tersebut.
"""

import argparse
import json
import os
import random
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_CLI = ROOT / "build" / "silkroute_cli"
BEST_PATH = ROOT / "ml_training" / "best_params.json"
REPORT_PATH = ROOT / "ml_training" / "tuning_report.json"


# --- Pastikan Optuna tersedia (re-exec ke .venv bila perlu) -----------------
def _reexec_with_venv_if_needed():
    try:
        import optuna  # noqa: F401
        return
    except Exception:
        pass
    if os.environ.get("SILKROUTE_ML_REEXEC") == "1":
        return
    venv_py = Path(__file__).resolve().parent / ".venv" / "bin" / "python"
    if venv_py.exists() and os.path.realpath(sys.executable) != os.path.realpath(str(venv_py)):
        os.environ["SILKROUTE_ML_REEXEC"] = "1"
        os.execv(str(venv_py), [str(venv_py), os.path.abspath(__file__)] + sys.argv[1:])


_reexec_with_venv_if_needed()

try:
    import optuna
    HAVE_OPTUNA = True
except Exception:
    HAVE_OPTUNA = False


# --- Definisi set board ------------------------------------------------------
# TUNING: seed 100-an, ukuran bervariasi. TIDAK dipakai saat validasi.
TUNING_BOARDS = [
    {"name": "tune-40x30-n30", "w": 40, "h": 30, "nets": 30, "seed": 100},
    {"name": "tune-50x35-n40", "w": 50, "h": 35, "nets": 40, "seed": 101},
    {"name": "tune-60x40-n50", "w": 60, "h": 40, "nets": 50, "seed": 102},
    {"name": "tune-60x40-n60", "w": 60, "h": 40, "nets": 60, "seed": 103},
    {"name": "tune-70x45-n70", "w": 70, "h": 45, "nets": 70, "seed": 104},
]

# 5 benchmark BAKU (K6) untuk validasi; tidak dipakai saat tuning.
BENCHMARKS = [
    {"name": "small", "w": 60, "h": 40, "nets": 40, "seed": 1},
    {"name": "mid-a", "w": 60, "h": 40, "nets": 60, "seed": 2},
    {"name": "mid-b", "w": 60, "h": 40, "nets": 60, "seed": 3},
    {"name": "mid-c", "w": 60, "h": 40, "nets": 60, "seed": 4},
    {"name": "large", "w": 100, "h": 70, "nets": 150, "seed": 7},
]

DEFAULT_PARAMS = {
    "maxIter": 40,
    "viaCost": 6.0,
    "bendCost": 1.0,
    "histInc": 0.6,
    "presInit": 0.5,
    "presMult": 1.5,
    "order": "hpwl_desc",
    "orderSeed": 1,
}

ORDER_VALUES = ["hpwl_desc", "hpwl_asc", "random"]

# Penalti invalid harus mendominasi panjang/via/waktu (K5).
PENALTY_FAILED_NET = 200_000.0
PENALTY_OVERUSE = 50_000.0
PENALTY_VERIFY = 200_000.0
W_LENGTH = 1.0
W_VIA = 8.0
W_MS = 0.25


def run_cli(cli, board, params=None, timeout=180):
    cmd = [
        str(cli),
        "--w", str(board["w"]),
        "--h", str(board["h"]),
        "--nets", str(board["nets"]),
        "--seed", str(board["seed"]),
        "--json",
    ]
    if params is not None:
        cmd += [
            "--maxIter", str(int(params["maxIter"])),
            "--viaCost", f"{params['viaCost']:.6f}",
            "--bendCost", f"{params['bendCost']:.6f}",
            "--histInc", f"{params['histInc']:.6f}",
            "--presInit", f"{params['presInit']:.6f}",
            "--presMult", f"{params['presMult']:.6f}",
            "--order", str(params["order"]),
            "--orderSeed", str(int(params["orderSeed"])),
        ]
    try:
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return {"_error": "timeout"}
    text = out.stdout.strip()
    line = text.splitlines()[-1] if text else ""
    try:
        return json.loads(line)
    except Exception:
        return {"_error": (out.stderr or text or "output bukan JSON")[-300:]}


def board_score(d):
    """Skor satu board; invalid dihukum jauh lebih berat (K5)."""
    if "_error" in d:
        return 1e12
    total = int(d.get("total", 0))
    routed = int(d.get("routed", 0))
    overuse = int(d.get("overused", 0))
    failed = max(0, total - routed)
    verify_ok = bool(d.get("verify"))
    length = float(d.get("length", 0))
    vias = float(d.get("vias", 0))
    ms = float(d.get("ms", 0.0))
    return (
        PENALTY_FAILED_NET * failed
        + PENALTY_OVERUSE * overuse
        + (0.0 if verify_ok else PENALTY_VERIFY)
        + W_LENGTH * length
        + W_VIA * vias
        + W_MS * ms
    )


def evaluate(cli, params):
    scores = []
    for board in TUNING_BOARDS:
        d = run_cli(cli, board, params)
        scores.append(board_score(d))
    return sum(scores) / len(scores)


def sample_random(rng):
    return {
        "maxIter": rng.randint(2, 20) * 5,
        "viaCost": rng.uniform(1.0, 15.0),
        "bendCost": rng.uniform(0.0, 4.0),
        "histInc": rng.uniform(0.0, 2.0),
        "presInit": rng.uniform(0.0, 2.0),
        "presMult": rng.uniform(1.0, 3.0),
        "order": rng.choice(ORDER_VALUES),
        "orderSeed": 1,
    }


def suggest(trial):
    return {
        "maxIter": trial.suggest_int("maxIter", 10, 100, step=5),
        "viaCost": trial.suggest_float("viaCost", 1.0, 15.0),
        "bendCost": trial.suggest_float("bendCost", 0.0, 4.0),
        "histInc": trial.suggest_float("histInc", 0.0, 2.0),
        "presInit": trial.suggest_float("presInit", 0.0, 2.0),
        "presMult": trial.suggest_float("presMult", 1.0, 3.0),
        "order": trial.suggest_categorical("order", ORDER_VALUES),
        "orderSeed": 1,
    }


def fmt_params(p):
    return (
        f"maxIter={p['maxIter']} viaCost={p['viaCost']:.2f} bendCost={p['bendCost']:.2f} "
        f"histInc={p['histInc']:.2f} presInit={p['presInit']:.2f} "
        f"presMult={p['presMult']:.2f} order={p['order']}"
    )


def validate(cli, params, label):
    rows = []
    for b in BENCHMARKS:
        d = run_cli(cli, b, params, timeout=300)
        total = int(d.get("total", 0))
        routed = int(d.get("routed", 0))
        completion = (100.0 * routed / total) if total else 0.0
        rows.append({
            "benchmark": b["name"],
            "config": label,
            "w": b["w"], "h": b["h"], "nets": b["nets"], "seed": b["seed"],
            "completion": completion,
            "routed": routed, "total": total,
            "overused": int(d.get("overused", -1)),
            "vias": int(d.get("vias", -1)),
            "length": int(d.get("length", -1)),
            "iterations": int(d.get("iterations", -1)),
            "ms": float(d.get("ms", 0.0)),
            "verify": bool(d.get("verify", False)),
            "score": board_score(d),
        })
    return rows


def print_table(rows):
    print(f"{'benchmark':<9} {'config':<8} {'compl':>7} {'over':>5} {'via':>5} "
          f"{'length':>7} {'iter':>5} {'ms':>9} {'verify':<7}")
    print("-" * 78)
    for r in rows:
        print(f"{r['benchmark']:<9} {r['config']:<8} {r['completion']:>6.1f}% "
              f"{r['overused']:>5} {r['vias']:>5} {r['length']:>7} "
              f"{r['iterations']:>5} {r['ms']:>9.1f} "
              f"{'LULUS' if r['verify'] else 'GAGAL':<7}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--trials", type=int, default=100)
    ap.add_argument("--seed", type=int, default=12345, help="seed Optuna/random")
    ap.add_argument("--cli", default=str(DEFAULT_CLI))
    args = ap.parse_args()

    cli = Path(args.cli)
    if not cli.exists():
        print(f"CLI tidak ditemukan: {cli}", file=sys.stderr)
        print("Jalankan ./run.sh build terlebih dahulu.", file=sys.stderr)
        return 2

    mode = "optuna" if HAVE_OPTUNA else "random"
    print(f"[tune] mode={mode} trials={args.trials} seed={args.seed}")
    print(f"[tune] CLI={cli}")
    print(f"[tune] board tuning (TIDAK dipakai validasi): {len(TUNING_BOARDS)}")
    for b in TUNING_BOARDS:
        print(f"        {b['name']} {b['w']}x{b['h']} nets={b['nets']} seed={b['seed']}")
    print(f"[tune] benchmark validasi: {', '.join(b['name'] for b in BENCHMARKS)}")

    best_params = dict(DEFAULT_PARAMS)
    best_value = float("inf")
    best_trial_number = -1
    history = []

    if HAVE_OPTUNA:
        optuna.logging.set_verbosity(optuna.logging.WARNING)
        sampler = optuna.samplers.TPESampler(seed=args.seed)
        study = optuna.create_study(direction="minimize", sampler=sampler)

        def objective(trial):
            params = suggest(trial)
            value = evaluate(cli, params)
            return value

        def callback(study, trial):
            nonlocal best_params, best_value, best_trial_number
            history.append({"trial": trial.number, "value": trial.value,
                            "params": trial.params})
            if trial.value is not None and trial.value < best_value:
                best_value = trial.value
                best_trial_number = trial.number
                best_params = dict(trial.params)
                best_params["orderSeed"] = 1
                print(f"[{trial.number + 1}/{args.trials}] NEW BEST {best_value:.2f} | "
                      f"{fmt_params(best_params)}", flush=True)
            else:
                v = trial.value if trial.value is not None else float("nan")
                print(f"[{trial.number + 1}/{args.trials}] {v:.2f}", flush=True)
            # Simpan progres agar tidak hilang bila dihentikan.
            if (trial.number + 1) % 10 == 0 or trial.number + 1 == args.trials:
                _write_best(args, mode, best_params, best_value, best_trial_number, history)

        study.optimize(objective, n_trials=args.trials, callbacks=[callback])
        best_params = dict(study.best_params)
        best_params["orderSeed"] = 1
        best_value = study.best_value
        best_trial_number = study.best_trial.number
    else:
        print("[tune] PERINGATAN: Optuna tidak tersedia; memakai random search.",
              file=sys.stderr)
        rng = random.Random(args.seed)
        for i in range(args.trials):
            params = sample_random(rng)
            value = evaluate(cli, params)
            history.append({"trial": i, "value": value, "params": params})
            if value < best_value:
                best_value = value
                best_trial_number = i
                best_params = params
                tag = f"NEW BEST {best_value:.2f}"
            else:
                tag = f"{value:.2f}"
            print(f"[{i + 1}/{args.trials}] {tag} | {fmt_params(params)}", flush=True)
            if (i + 1) % 10 == 0 or i + 1 == args.trials:
                _write_best(args, mode, best_params, best_value, best_trial_number, history)

    _write_best(args, mode, best_params, best_value, best_trial_number, history)

    # --- Validasi pada 5 benchmark BAKU (default vs tuned) ---
    print("\n[tune] Validasi 5 benchmark baku: default vs tuned ...")
    rows_default = validate(cli, DEFAULT_PARAMS, "default")
    rows_tuned = validate(cli, best_params, "tuned")
    rows = rows_default + rows_tuned

    print("\n=== Perbandingan default vs tuned ===")
    print_table(rows)

    def valid_count(rs):
        return sum(1 for r in rs if r["verify"] and r["overused"] == 0)

    def avg_score(rs):
        return sum(r["score"] for r in rs) / len(rs)

    summary = {
        "default_valid": valid_count(rows_default),
        "tuned_valid": valid_count(rows_tuned),
        "n_benchmarks": len(BENCHMARKS),
        "default_avg_score": avg_score(rows_default),
        "tuned_avg_score": avg_score(rows_tuned),
    }
    summary["tuned_helps"] = (
        summary["tuned_avg_score"] < summary["default_avg_score"]
        and summary["tuned_valid"] >= summary["default_valid"]
    )

    print("\n=== Ringkasan ===")
    print(f"Valid (verify LULUS & overuse 0): default {summary['default_valid']}/"
          f"{summary['n_benchmarks']} vs tuned {summary['tuned_valid']}/"
          f"{summary['n_benchmarks']}")
    print(f"Skor rata-rata (kecil lebih baik): default "
          f"{summary['default_avg_score']:.2f} vs tuned "
          f"{summary['tuned_avg_score']:.2f}")
    if summary["tuned_helps"]:
        print("Kesimpulan: tuning MEMBANTU pada set validasi.")
    else:
        print("Kesimpulan: tuning TIDAK terbukti membantu pada set validasi "
              "(hasil default lebih baik atau sama).")

    report = {
        "mode": mode,
        "trials": args.trials,
        "seed": args.seed,
        "cli": str(cli),
        "tuning_boards": TUNING_BOARDS,
        "benchmarks": BENCHMARKS,
        "default_params": DEFAULT_PARAMS,
        "tuned_params": best_params,
        "best_objective": best_value,
        "best_trial": best_trial_number,
        "score_weights": {
            "penalty_failed_net": PENALTY_FAILED_NET,
            "penalty_overuse": PENALTY_OVERUSE,
            "penalty_verify": PENALTY_VERIFY,
            "w_length": W_LENGTH, "w_via": W_VIA, "w_ms": W_MS,
        },
        "validation": rows,
        "summary": summary,
    }
    REPORT_PATH.write_text(json.dumps(report, indent=2))
    print(f"\n[tune] best params -> {BEST_PATH}")
    print(f"[tune] laporan      -> {REPORT_PATH}")
    return 0


def _write_best(args, mode, best_params, best_value, best_trial_number, history):
    payload = {
        "params": best_params,
        "objective": best_value,
        "optuna_seed": args.seed,
        "n_trials": args.trials,
        "search": mode,
        "best_trial": best_trial_number,
        "tuning_boards": TUNING_BOARDS,
        "validation_benchmarks": [b["name"] for b in BENCHMARKS],
        "score_formula": (
            "mean over tuning boards of "
            f"{PENALTY_FAILED_NET:g}*failedNets + {PENALTY_OVERUSE:g}*overuse "
            f"+ {PENALTY_VERIFY:g}*(verify?0:1) + {W_LENGTH:g}*length "
            f"+ {W_VIA:g}*vias + {W_MS:g}*ms"
        ),
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "history": history,
    }
    BEST_PATH.write_text(json.dumps(payload, indent=2))


if __name__ == "__main__":
    raise SystemExit(main())
