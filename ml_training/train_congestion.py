#!/usr/bin/env python3
"""Latih CNN kecil: fitur board -> heatmap kemacetan, ekspor ONNX (tahap3/task4).

Alur:
  1. Hasilkan dataset heatmap dengan `silkroute_export_heatmap` (C++).
  2. Latih CNN (PyTorch, CPU) pada sebagian sampel, evaluasi pada sisanya.
  3. Ekspor `ml_training/model/congestion.onnx` + tulis metrik.

Jalankan tanpa argumen: `python3 ml_training/train_congestion.py`.
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
EXPORTER = BUILD / "silkroute_export_heatmap"
DATA_DIR = ROOT / "ml_training" / "data" / "heatmaps"
MODEL_DIR = ROOT / "ml_training" / "model"
ONNX_PATH = MODEL_DIR / "congestion.onnx"
REPORT_JSON = ROOT / "ml_training" / "congestion_report.json"
REPORT_MD = ROOT / "ml_training" / "CONGESTION_REPORT.md"


def reexec_in_venv_if_needed() -> None:
    """`python3 train_congestion.py` tetap jalan bila torch hanya ada di .venv."""
    venv_py = ROOT / "ml_training" / ".venv" / "bin" / "python"
    if not venv_py.exists() or Path(sys.executable).resolve() == venv_py.resolve():
        return
    try:
        import torch  # noqa: F401
    except Exception:
        os.execv(str(venv_py), [str(venv_py), str(Path(__file__).resolve()), *sys.argv[1:]])


def ensure_exporter() -> None:
    if EXPORTER.exists():
        return
    if not BUILD.exists():
        raise SystemExit("build/ belum ada; jalankan `cmake -S . -B build` dulu")
    print("[dataset] membangun target silkroute_export_heatmap ...")
    subprocess.run(
        ["cmake", "--build", str(BUILD), "--target", "silkroute_export_heatmap"],
        check=True,
    )


def generate_dataset(count: int, seed0: int, max_iter: int, gw: int, gh: int,
                     regenerate: bool) -> None:
    ensure_exporter()
    expected = len(list(DATA_DIR.glob("sample_*.txt"))) if DATA_DIR.exists() else 0
    if expected == count and not regenerate:
        print(f"[dataset] memakai {count} sampel yang sudah ada di {DATA_DIR}")
        return
    DATA_DIR.mkdir(parents=True, exist_ok=True)
    for p in DATA_DIR.glob("sample_*.txt"):
        p.unlink()
    print(f"[dataset] ekspor {count} sampel (maxIter={max_iter}, grid {gw}x{gh}) ...")
    subprocess.run(
        [
            str(EXPORTER),
            "--count", str(count),
            "--out", str(DATA_DIR),
            "--seed0", str(seed0),
            "--maxIter", str(max_iter),
            "--gw", str(gw),
            "--gh", str(gh),
        ],
        check=True,
    )


def load_samples(gw: int, gh: int) -> np.ndarray:
    files = sorted(DATA_DIR.glob("sample_*.txt"))
    if not files:
        raise SystemExit(f"tidak ada sampel di {DATA_DIR}")
    xs = []
    for f in files:
        lines = f.read_text().splitlines()
        header = [int(v) for v in lines[0].split()]
        fw, fh, _layers, fgw, fgh = header[:5]
        if (fgw, fgh) != (gw, gh):
            raise SystemExit(f"grid {fgw}x{fgh} di {f.name} != {gw}x{gh}")
        vals = np.array(" ".join(lines[1:]).split(), dtype=np.float32)
        if vals.size != 3 * fgw * fgh:
            raise SystemExit(f"jumlah nilai tak terduga di {f.name}: {vals.size}")
        xs.append(vals.reshape(3, fgh, fgw))
    return np.stack(xs, axis=0)


def build_model(torch):
    nn = torch.nn

    class CongestionCNN(nn.Module):
        def __init__(self):
            super().__init__()
            self.net = nn.Sequential(
                nn.Conv2d(2, 16, 3, padding=1),
                nn.ReLU(),
                nn.Conv2d(16, 16, 3, padding=1),
                nn.ReLU(),
                nn.Conv2d(16, 1, 1),
                nn.Sigmoid(),
            )

        def forward(self, x):
            return self.net(x)

    return CongestionCNN()


def pearson(a: np.ndarray, b: np.ndarray) -> float:
    a = a.reshape(-1)
    b = b.reshape(-1)
    a = a - a.mean()
    b = b - b.mean()
    denom = float(np.sqrt((a * a).sum() * (b * b).sum()))
    return float((a * b).sum() / denom) if denom > 1e-12 else 0.0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--count", type=int, default=160)
    ap.add_argument("--seed0", type=int, default=4000)
    ap.add_argument("--max-iter", type=int, default=1,
                    help="iterasi routing untuk label (kecil = lebih banyak kemacetan)")
    ap.add_argument("--gw", type=int, default=32)
    ap.add_argument("--gh", type=int, default=32)
    ap.add_argument("--epochs", type=int, default=80)
    ap.add_argument("--batch", type=int, default=16)
    ap.add_argument("--lr", type=float, default=1e-3)
    ap.add_argument("--seed", type=int, default=12345)
    ap.add_argument("--regenerate", action="store_true")
    args = ap.parse_args()

    generate_dataset(args.count, args.seed0, args.max_iter, args.gw, args.gh,
                     args.regenerate)
    data = load_samples(args.gw, args.gh)

    try:
        import torch
    except Exception as exc:  # pragma: no cover
        raise SystemExit(
            "PyTorch belum terpasang. Contoh:\n"
            "  uv venv --python 3.12 ml_training/.venv\n"
            "  uv pip install --python ml_training/.venv/bin/python "
            "--index-url https://download.pytorch.org/whl/cpu torch\n"
            "  uv pip install --python ml_training/.venv/bin/python onnx onnxruntime\n"
            f"({exc})"
        )

    torch.manual_seed(args.seed)
    np.random.seed(args.seed)
    rng = np.random.RandomState(args.seed)
    perm = rng.permutation(len(data))
    n_val = max(1, len(data) // 5)
    val_idx = perm[:n_val]
    train_idx = perm[n_val:]

    x_all = torch.from_numpy(data[:, :2].copy())
    y_all = torch.from_numpy(data[:, 2:3].copy())

    x_train, y_train = x_all[train_idx], y_all[train_idx]
    x_val, y_val = x_all[val_idx], y_all[val_idx]

    model = build_model(torch)
    opt = torch.optim.Adam(model.parameters(), lr=args.lr)
    loss_fn = torch.nn.MSELoss()

    n = len(x_train)
    best_corr = -2.0
    best_mse = float("inf")
    best_state = None
    print(f"[latih] {len(train_idx)} train / {len(val_idx)} val, {args.epochs} epoch")
    for epoch in range(1, args.epochs + 1):
        model.train()
        order = torch.randperm(n)
        total = 0.0
        for start in range(0, n, args.batch):
            idx = order[start:start + args.batch]
            yb = y_train[idx]
            opt.zero_grad()
            out = model(x_train[idx])
            # Bobot lebih besar pada bin macet agar model tidak sekadar menebak nol.
            weight = 1.0 + 20.0 * yb
            loss = (weight * (out - yb) ** 2).mean()
            loss.backward()
            opt.step()
            total += float(loss.item()) * len(idx)
        model.eval()
        with torch.no_grad():
            val_pred = model(x_val)
            val_loss = float(loss_fn(val_pred, y_val).item())
        corr = pearson(val_pred.numpy(), y_val.numpy())
        if corr > best_corr or (corr == best_corr and val_loss < best_mse):
            best_corr = corr
            best_mse = val_loss
            best_state = {k: v.clone() for k, v in model.state_dict().items()}
        if epoch == 1 or epoch % 10 == 0:
            print(f"  epoch {epoch:3d}  train_wmse {total / n:.5f}  val_mse {val_loss:.5f}"
                  f"  val_r {corr:.3f}")

    if best_state is not None:
        model.load_state_dict(best_state)
    model.eval()

    with torch.no_grad():
        pred = model(x_val).numpy()
    gt = y_val.numpy()
    mse = float(np.mean((pred - gt) ** 2))
    mae = float(np.mean(np.abs(pred - gt)))
    corr = pearson(pred, gt)
    base_mse = float(np.mean((gt - gt.mean()) ** 2))
    print(f"[eval] val_mse={mse:.6f} val_mae={mae:.6f} pearson={corr:.4f} "
          f"(var target={base_mse:.6f})")

    MODEL_DIR.mkdir(parents=True, exist_ok=True)
    dummy = torch.zeros(1, 2, args.gh, args.gw)
    torch.onnx.export(
        model,
        dummy,
        str(ONNX_PATH),
        input_names=["input"],
        output_names=["congestion"],
        opset_version=17,
        dynamic_axes={"input": {0: "batch"}, "congestion": {0: "batch"}},
    )
    print(f"[onnx] model ditulis ke {ONNX_PATH.relative_to(ROOT)}")

    ort_mse = None
    try:
        import onnxruntime as ort
        sess = ort.InferenceSession(str(ONNX_PATH), providers=["CPUExecutionProvider"])
        ort_out = sess.run(["congestion"], {"input": x_val.numpy()})[0]
        ort_mse = float(np.mean((ort_out - gt) ** 2))
        print(f"[onnx] cek onnxruntime: mse={ort_mse:.6f} (harus ~= val_mse)")
    except Exception as exc:
        print(f"[onnx] peringatan: gagal cek onnxruntime: {exc}")

    report = {
        "samples": int(len(data)),
        "train": int(len(train_idx)),
        "val": int(len(val_idx)),
        "grid": [args.gw, args.gh],
        "max_iter_label": args.max_iter,
        "epochs": args.epochs,
        "val_mse": mse,
        "val_mae": mae,
        "pearson": corr,
        "target_variance": base_mse,
        "onnxruntime_mse": ort_mse,
        "onnx_path": str(ONNX_PATH.relative_to(ROOT)),
        "input": "float32[1,2,gh,gw] (channel0=pinDensity, channel1=netBbox)",
        "output": "float32[1,1,gh,gw] (kemacetan 0..1)",
        "seed": args.seed,
    }
    REPORT_JSON.write_text(json.dumps(report, indent=2) + "\n")

    lines = [
        "# Laporan prediktor kemacetan (tahap3/task4)",
        "",
        f"- Sampel: {report['samples']} (train {report['train']} / val {report['val']})",
        f"- Grid: {args.gw}x{args.gh}, label dari routing {args.max_iter} iterasi",
        f"- Val MSE: {mse:.6f} (varians target {base_mse:.6f})",
        f"- Val MAE: {mae:.6f}",
        f"- Korelasi Pearson (val): {corr:.4f}",
        f"- ONNX Runtime MSE: {ort_mse if ort_mse is not None else 'n/a'}",
        f"- Model: `{report['onnx_path']}`",
        "",
        "Bias ini hanya membimbing cost awal router; `verify()` tetap wajib lulus.",
        "",
    ]
    REPORT_MD.write_text("\n".join(lines))
    print(f"[laporan] {REPORT_JSON.relative_to(ROOT)} , {REPORT_MD.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    reexec_in_venv_if_needed()
    sys.exit(main())
