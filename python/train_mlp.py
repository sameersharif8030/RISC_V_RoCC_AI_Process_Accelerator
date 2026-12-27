#!/usr/bin/env python3
# Phase 4: train 784->16->10 INT8 MLPs with numpy only, run the quantization
# study, and export quantized parameters plus packed test images/labels.
#
# Outputs under results/phase4/:
#   params/<dataset>.json          quantized INT8 weights, INT32 biases, shifts
#   float_params/<dataset>.npz     float weights/biases used by the study
#   testdata/<dataset>_test.h      packed test images + labels (C headers)
#   metrics.json                   float/quantized full-test-set accuracy
#   quant_study.json               clipping schemes, saturation, logit errors,
#                                  legacy-bias-scale before/after comparison
# Training seed and hyperparameters are fixed for reproducibility.
from __future__ import annotations

import gzip
import json
import math
import struct
import sys
from pathlib import Path

import numpy as np

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "golden"))
from model import LayerParams, infer

RESULTS = REPO / "results" / "phase4"
PARAMS = RESULTS / "params"
FLOAT_PARAMS = RESULTS / "float_params"
TESTDATA = RESULTS / "testdata"
LEGACY_PARAMS = REPO / ".tmp" / "legacy_params"
for _d in (PARAMS, FLOAT_PARAMS, TESTDATA):
    _d.mkdir(parents=True, exist_ok=True)

SEED = 20261226
INT32_MIN = -(2**31)
INT32_MAX = 2**31 - 1


# ---------------- IDX loading ----------------
def load_idx_images(path: Path) -> np.ndarray:
    with gzip.open(path, "rb") as f:
        magic, n, rows, cols = struct.unpack(">IIII", f.read(16))
        if magic != 2051:
            raise ValueError(f"bad idx image magic {magic}")
        buf = f.read(n * rows * cols)
        return np.frombuffer(buf, dtype=np.uint8).reshape(n, rows * cols).astype(np.float64)


def load_idx_labels(path: Path) -> np.ndarray:
    with gzip.open(path, "rb") as f:
        magic, n = struct.unpack(">II", f.read(8))
        if magic != 2049:
            raise ValueError(f"bad idx label magic {magic}")
        buf = f.read(n)
        return np.frombuffer(buf, dtype=np.uint8)


DATASETS = {
    "mnist": {
        "train_img": REPO / "data" / "mnist_train-images-idx3-ubyte.gz",
        "train_lbl": REPO / "data" / "mnist_train-labels-idx1-ubyte.gz",
        "test_img": REPO / "data" / "mnist_t10k-images-idx3-ubyte.gz",
        "test_lbl": REPO / "data" / "mnist_t10k-labels-idx1-ubyte.gz",
    },
    "fmnist": {
        "train_img": REPO / "data" / "fmnist_train-images-idx3-ubyte.gz",
        "train_lbl": REPO / "data" / "fmnist_train-labels-idx1-ubyte.gz",
        "test_img": REPO / "data" / "fmnist_t10k-images-idx3-ubyte.gz",
        "test_lbl": REPO / "data" / "fmnist_t10k-labels-idx1-ubyte.gz",
    },
    "kmnist": {
        "train_img": REPO / "data" / "kmnist_train-images-idx3-ubyte.gz",
        "train_lbl": REPO / "data" / "kmnist_train-labels-idx1-ubyte.gz",
        "test_img": REPO / "data" / "kmnist_t10k-images-idx3-ubyte.gz",
        "test_lbl": REPO / "data" / "kmnist_t10k-labels-idx1-ubyte.gz",
    },
}


# ---------------- MLP training (float, numpy) ----------------
def relu(x: np.ndarray) -> np.ndarray:
    return np.maximum(x, 0)


def relu_grad(x: np.ndarray) -> np.ndarray:
    return (x > 0).astype(x.dtype)


def train(
    X: np.ndarray,
    y: np.ndarray,
    H: int = 16,
    epochs: int = 200,
    lr: float = 0.01,
    lr_decay: float = 0.985,
    l2: float = 1e-4,
    batch_size: int = 256,
    beta1: float = 0.9,
    beta2: float = 0.999,
    eps: float = 1e-8,
    seed: int = SEED,
) -> tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
    """Deterministic mini-batch Adam training with cross-entropy loss.

    Adam (beta1/beta2 bias-corrected) with mini-batches of 256, 200 epochs,
    lr decay 0.985/epoch and L2 1e-4. Reproducible given SEED.
    """
    n, d = X.shape
    K = 10
    rng2 = np.random.default_rng(seed)
    W1 = rng2.normal(0, math.sqrt(2.0 / d), size=(d, H)).astype(np.float64)
    b1 = np.zeros(H, dtype=np.float64)
    W2 = rng2.normal(0, math.sqrt(2.0 / H), size=(H, K)).astype(np.float64)
    b2 = np.zeros(K, dtype=np.float64)
    Y = np.eye(K)[y.astype(int)]

    mW1 = np.zeros_like(W1)
    vW1 = np.zeros_like(W1)
    mb1 = np.zeros_like(b1)
    vb1 = np.zeros_like(b1)
    mW2 = np.zeros_like(W2)
    vW2 = np.zeros_like(W2)
    mb2 = np.zeros_like(b2)
    vb2 = np.zeros_like(b2)
    t = 0

    for _ep in range(epochs):
        perm = rng2.permutation(n)
        for i in range(0, n, batch_size):
            idx = perm[i : i + batch_size]
            xb = X[idx]
            yb = Y[idx]
            z1 = xb @ W1 + b1
            a1 = relu(z1)
            z2 = a1 @ W2 + b2
            z2s = z2 - z2.max(axis=1, keepdims=True)
            e = np.exp(z2s)
            p = e / e.sum(axis=1, keepdims=True)
            dz2 = (p - yb) / len(xb)
            dW2 = a1.T @ dz2 + 2 * l2 * W2
            db2 = dz2.sum(axis=0)
            da1 = dz2 @ W2.T
            dz1 = da1 * relu_grad(z1)
            dW1 = xb.T @ dz1 + 2 * l2 * W1
            db1 = dz1.sum(axis=0)

            grads = [dW1, db1, dW2, db2]
            ms = [mW1, mb1, mW2, mb2]
            vs = [vW1, vb1, vW2, vb2]
            ws = [W1, b1, W2, b2]
            t += 1
            for g, m, v, w in zip(grads, ms, vs, ws):
                m[:] = beta1 * m + (1.0 - beta1) * g
                v[:] = beta2 * v + (1.0 - beta2) * (g * g)
                mc = m / (1.0 - beta1**t)
                vc = v / (1.0 - beta2**t)
                w -= lr * mc / (np.sqrt(vc) + eps)
        lr *= lr_decay
    return W1, b1, W2, b2


def accuracy_float(
    X: np.ndarray, y: np.ndarray, W1: np.ndarray, b1: np.ndarray, W2: np.ndarray, b2: np.ndarray
) -> float:
    z1 = relu(X @ W1 + b1)
    z2 = z1 @ W2 + b2
    pred = z2.argmax(axis=1)
    return float((pred == y).mean())


# ---------------- Quantization study helpers ----------------
def activation_clip_schemes(X_calib: np.ndarray) -> dict[str, float]:
    """Candidate symmetric activation clip magnitudes from calibration split."""
    vals = np.abs(X_calib).reshape(-1)
    schemes = {
        "maxabs": float(vals.max()),
        "p99.9": float(np.quantile(vals, 0.999)),
        "p99.5": float(np.quantile(vals, 0.995)),
    }
    candidates = np.unique(
        np.concatenate([np.quantile(vals, np.linspace(0.9, 1.0, 21)), [vals.max()]])
    )
    best_mse = None
    best_c = None
    for c in candidates:
        clipped = np.clip(X_calib, -c, c)
        mse = float(np.mean((X_calib - clipped) ** 2))
        if best_mse is None or mse < best_mse - 1e-18 or (
            abs(mse - best_mse) <= 1e-18 and c > best_c
        ):
            best_mse = mse
            best_c = float(c)
    schemes["mse"] = float(best_c)
    return schemes


def shift_floor_int64(v: np.ndarray, s: int) -> np.ndarray:
    return np.right_shift(v.astype(np.int64), s)


def cross_entropy(logits: np.ndarray, y: np.ndarray) -> float:
    logits64 = logits.astype(np.float64)
    m = logits64.max(axis=1, keepdims=True)
    lse = np.log(np.exp(logits64 - m).sum(axis=1))
    rows = np.arange(len(y))
    return float(np.mean(lse - (logits64[rows, y.astype(int)] - m[:, 0])))


def quantize_with_clip(
    W1: np.ndarray,
    b1: np.ndarray,
    W2: np.ndarray,
    b2: np.ndarray,
    X_calib: np.ndarray,
    y_calib: np.ndarray,
    X_val: np.ndarray,
    y_val: np.ndarray,
    clip_val: float,
) -> dict:
    """Quantize both layers using symmetric INT8 and choose shifts by validation.

    Bias scaling:
      layer 1: B1q = round(b1 * S_in * S_w1)
      layer 2: the layer-1 quantized activation code has scale
               S_h1 = S_in * S_w1 / 2^s1, so layer-2 bias must be
               B2q = round(b2 * S_h1 * S_w2), which depends on s1.
    The (s1, s2) pair is selected by maximizing validation accuracy, breaking
    ties by lower validation cross-entropy and then smaller shifts.
    """
    S_in = 127.0 / clip_val if clip_val > 0 else 1.0
    S_w1 = 127.0 / float(np.max(np.abs(W1)))
    S_w2 = 127.0 / float(np.max(np.abs(W2)))
    W1q = np.clip(np.round(W1 * S_w1), -128, 127).astype(np.int8).T
    W2q = np.clip(np.round(W2 * S_w2), -128, 127).astype(np.int8).T
    B1q = np.clip(
        np.round(b1 * S_in * S_w1), INT32_MIN, INT32_MAX
    ).astype(np.int32)

    Xcal_q = np.clip(np.round(X_calib * S_in), -128, 127).astype(np.int64)
    Xval_q = np.clip(np.round(X_val * S_in), -128, 127).astype(np.int64)
    acc1_c = Xcal_q @ W1q.T + B1q.astype(np.int64)
    acc1_v = Xval_q @ W1q.T + B1q.astype(np.int64)

    best = None
    for s1 in range(25):
        h1_c = np.clip(shift_floor_int64(acc1_c, s1), 0, 127)
        h1_v = np.clip(shift_floor_int64(acc1_v, s1), 0, 127)
        S_h1 = (S_in * S_w1) / float(1 << s1)
        B2q = np.clip(
            np.round(b2 * S_h1 * S_w2), INT32_MIN, INT32_MAX
        ).astype(np.int32)
        acc2_v = h1_v @ W2q.T + B2q.astype(np.int64)
        for s2 in range(25):
            shifted = shift_floor_int64(acc2_v, s2)
            outv = np.clip(shifted, 0, 127).astype(np.int8)
            pred = outv.argmax(axis=1)
            val_acc = float((pred == y_val).mean())
            val_loss = cross_entropy(shifted, y_val)
            key = (val_acc, -val_loss, -s1, -s2)
            if best is None or key > best[0]:
                best = (key, s1, s2, B2q, val_loss)
    assert best is not None
    (_, s1, s2, B2q, val_loss) = best
    S_h1 = (S_in * S_w1) / float(1 << s1)
    h1_c = np.clip(shift_floor_int64(acc1_c, s1), 0, 127)
    acc2_c = h1_c @ W2q.T + B2q.astype(np.int64)
    out_c = np.clip(shift_floor_int64(acc2_c, s2), 0, 127)
    val_acc = float((np.clip(shift_floor_int64(acc2_v, s2), 0, 127).argmax(axis=1) == y_val).mean())
    cal_acc = float((out_c.argmax(axis=1) == y_calib).mean())
    return {
        "W1q": W1q,
        "B1q": B1q,
        "W2q": W2q,
        "B2q": B2q,
        "shift1": int(s1),
        "shift2": int(s2),
        "S_in": float(S_in),
        "S_w1": float(S_w1),
        "S_w2": float(S_w2),
        "S_h1": float(S_h1),
        "clip_val": float(clip_val),
        "val_acc": float(val_acc),
        "val_loss": float(val_loss),
        "cal_acc": float(cal_acc),
    }


def quant_infer_stats(X_norm: np.ndarray, y: np.ndarray, q: dict) -> dict:
    """Run integer inference and collect accuracy + quantization diagnostics."""
    Xq = np.clip(np.round(X_norm * q["S_in"]), -128, 127).astype(np.int8)
    params = [
        LayerParams(weights=q["W1q"], bias=q["B1q"], shift=int(q["shift1"])),
        LayerParams(weights=q["W2q"], bias=q["B2q"], shift=int(q["shift2"])),
    ]
    logits, preds = infer(Xq, params)
    acc = float((preds == y).mean())

    x64 = Xq.astype(np.int64)
    z1q = x64 @ q["W1q"].astype(np.int64).T + q["B1q"].astype(np.int64)
    s1_shift = shift_floor_int64(z1q, q["shift1"])
    h1 = np.clip(s1_shift, 0, 127)
    z2q = h1 @ q["W2q"].astype(np.int64).T + q["B2q"].astype(np.int64)
    s2_shift = shift_floor_int64(z2q, q["shift2"])
    return {
        "accuracy": acc,
        "preds": preds,
        "logits_code": logits,
        "z1_range": [int(z1q.min()), int(z1q.max())],
        "z2_range": [int(z2q.min()), int(z2q.max())],
        "l1": saturation_rates(s1_shift),
        "l2": saturation_rates(s2_shift),
    }


def saturation_rates(shifted: np.ndarray) -> dict:
    return {
        "shifted_min": int(shifted.min()),
        "shifted_max": int(shifted.max()),
        "relu_zero_fraction": float(np.mean(shifted < 0)),
        "sat_hi_fraction": float(np.mean(shifted > 127)),
        "sat_lo_fraction": float(np.mean(shifted < -128)),
    }


def logit_error_stats(
    logits_code: np.ndarray, scale: float, z2_float: np.ndarray
) -> dict:
    deq = logits_code.astype(np.float64) / scale
    err = np.abs(deq - z2_float)
    flat = err.reshape(-1)
    return {
        "max_abs": float(flat.max()),
        "mean_abs": float(flat.mean()),
        "p99_abs": float(np.quantile(flat, 0.99)),
        "p99_9_abs": float(np.quantile(flat, 0.999)),
    }


def evaluate_legacy(
    payload: dict,
    Xte_norm: np.ndarray,
    yte: np.ndarray,
    z2_float: np.ndarray,
    W1: np.ndarray,
    W2: np.ndarray,
) -> dict | None:
    """Evaluate the historical Phase 4 params that scaled layer-2 bias by S_in."""
    layers = payload["layers"]
    W1q = np.asarray(layers[0]["weights"], dtype=np.int8)
    B1q = np.asarray(layers[0]["bias"], dtype=np.int32)
    s1 = int(layers[0]["shift"])
    W2q = np.asarray(layers[1]["weights"], dtype=np.int8)
    B2q = np.asarray(layers[1]["bias"], dtype=np.int32)
    s2 = int(layers[1]["shift"])
    S_in = float(payload.get("input_scale", 127.0))
    S_w1 = 127.0 / float(np.max(np.abs(W1)))
    S_w2 = 127.0 / float(np.max(np.abs(W2)))
    S_h1 = (S_in * S_w1) / float(1 << s1)
    scale2 = S_h1 * S_w2
    Xq = np.clip(np.round(Xte_norm * S_in), -128, 127).astype(np.int8)
    params = [
        LayerParams(weights=W1q, bias=B1q, shift=s1),
        LayerParams(weights=W2q, bias=B2q, shift=s2),
    ]
    logits, preds = infer(Xq, params)
    err = logit_error_stats(logits, scale2, z2_float)
    return {
        "accuracy": float((preds == yte).mean()),
        "logit_error": err,
        "shift1": s1,
        "shift2": s2,
    }


def pack_test_header(Xq: np.ndarray, y_test: np.ndarray, name: str, outpath: Path) -> None:
    """Pack already-quantized INT8 test images and labels into a C header."""
    n, d = Xq.shape
    Xq = np.asarray(Xq, dtype=np.int8)
    lines = [
        f"// {name} test set: {n} images x {d} pixels, generated by train_mlp.py seed={SEED}",
        f"#define {name.upper()}_N {n}",
        f"#define {name.upper()}_DIM {d}",
        f"static const int8_t {name}_test_img[{n}*{d}] = {{",
    ]
    flat = Xq.reshape(-1)
    for i in range(0, len(flat), 12):
        lines.append("    " + ", ".join(str(int(x)) for x in flat[i : i + 12]) + ",")
    lines.append("};")
    lines.append(f"static const int8_t {name}_test_lbl[{n}] = {{")
    for i in range(0, n, 12):
        lines.append("    " + ", ".join(str(int(x)) for x in y_test[i : i + 12]) + ",")
    lines.append("};")
    outpath.write_text("\n".join(lines) + "\n")


# ---------------- main ----------------
def main() -> None:
    metrics = {"seed": SEED, "datasets": {}}
    study = {
        "seed": SEED,
        "input_normalization": "raw_uint8 / 255.0",
        "datasets": {},
    }
    for name, paths in DATASETS.items():
        print(f"=== {name} ===")
        Xtr = load_idx_images(paths["train_img"]) / 255.0
        ytr = load_idx_labels(paths["train_lbl"])
        Xte = load_idx_images(paths["test_img"]) / 255.0
        yte = load_idx_labels(paths["test_lbl"])
        print(f"  train {Xtr.shape} test {Xte.shape}")

        W1, b1, W2, b2 = train(Xtr, ytr)
        acc_float = accuracy_float(Xte, yte, W1, b1, W2, b2)
        print(f"  float test accuracy: {acc_float:.4f}")
        np.savez_compressed(
            FLOAT_PARAMS / f"{name}.npz",
            W1=W1, b1=b1, W2=W2, b2=b2,
        )

        X_calib, y_calib = Xtr[:1000], ytr[:1000]
        X_val, y_val = Xtr[-1000:], ytr[-1000:]
        schemes = activation_clip_schemes(X_calib)
        scheme_rows = []
        best_q = None
        chosen_scheme = None
        for scheme, clip_val in schemes.items():
            qs = quantize_with_clip(
                W1, b1, W2, b2, X_calib, y_calib, X_val, y_val, clip_val
            )
            row = {
                "scheme": scheme,
                "clip_val": float(clip_val),
                "S_in": qs["S_in"],
                "shift1": qs["shift1"],
                "shift2": qs["shift2"],
                "val_acc": qs["val_acc"],
                "val_loss": qs["val_loss"],
                "cal_acc": qs["cal_acc"],
                "test_acc": quant_infer_stats(Xte, yte, qs)["accuracy"],
            }
            scheme_rows.append(row)
            key = (qs["val_acc"], -qs["val_loss"])
            if best_q is None or key > best_q[0]:
                best_q = (key, qs)
                chosen_scheme = scheme
        assert best_q is not None and chosen_scheme is not None
        q = best_q[1]

        stats = quant_infer_stats(Xte, yte, q)
        acc_q = stats["accuracy"]
        print(f"  quantized test accuracy: {acc_q:.4f}  "
              f"shifts l1={q['shift1']} l2={q['shift2']} scheme={chosen_scheme}")

        # Float logits for logit-error study.
        z1_float = Xte @ W1 + b1
        a1_float = relu(z1_float)
        z2_float = a1_float @ W2 + b2
        pred_float = z2_float.argmax(axis=1)
        scale2 = q["S_h1"] * q["S_w2"]
        logit_err = logit_error_stats(stats["logits_code"], scale2, z2_float)
        logit_err["prediction_agreement_with_float"] = float(
            (stats["preds"] == pred_float).mean()
        )
        logit_err["scale_out"] = float(scale2)

        # Before/after comparison against the historical max-abs params.
        legacy_path = LEGACY_PARAMS / f"{name}.json"
        legacy = None
        legacy_check = None
        if legacy_path.exists():
            legacy_payload = json.loads(legacy_path.read_text())
            legacy = evaluate_legacy(legacy_payload, Xte, yte, z2_float, W1, W2)
            legacy_check = {
                "weights_match_reproduced_train": bool(
                    np.array_equal(
                        np.asarray(legacy_payload["layers"][0]["weights"], dtype=np.int8),
                        q["W1q"],
                    )
                    and np.array_equal(
                        np.asarray(legacy_payload["layers"][1]["weights"], dtype=np.int8),
                        q["W2q"],
                    )
                ),
            }

        payload = {
            "dataset": name,
            "seed": SEED,
            "input_scale": float(q["S_in"]),
            "clip_scheme": chosen_scheme,
            "clip_val": float(q["clip_val"]),
            "float_accuracy": acc_float,
            "quant_accuracy": acc_q,
            "calibration": {
                "l1": {"shift": q["shift1"]},
                "l2": {"shift": q["shift2"]},
            },
            "layers": [
                {"weights": q["W1q"].tolist(), "bias": q["B1q"].tolist(), "shift": q["shift1"]},
                {"weights": q["W2q"].tolist(), "bias": q["B2q"].tolist(), "shift": q["shift2"]},
            ],
        }
        (PARAMS / f"{name}.json").write_text(json.dumps(payload, indent=1))

        Xq = np.clip(np.round(Xte * q["S_in"]), -128, 127).astype(np.int8)
        pack_test_header(Xq, yte, name, TESTDATA / f"{name}_test.h")

        metrics["datasets"][name] = {
            "n_test": len(yte),
            "float_accuracy": acc_float,
            "quant_accuracy": acc_q,
            "shift1": q["shift1"],
            "shift2": q["shift2"],
            "clip_scheme": chosen_scheme,
        }
        study["datasets"][name] = {
            "n_test": len(yte),
            "n_calibration": len(y_calib),
            "n_validation": len(y_val),
            "clip_schemes": scheme_rows,
            "chosen_scheme": chosen_scheme,
            "chosen_clip_val": float(q["clip_val"]),
            "input_scale": float(q["S_in"]),
            "weight_scales": {"W1": q["S_w1"], "W2": q["S_w2"]},
            "hidden_scale": q["S_h1"],
            "shift1": q["shift1"],
            "shift2": q["shift2"],
            "val_acc": q["val_acc"],
            "val_loss": q["val_loss"],
            "cal_acc": q["cal_acc"],
            "float_accuracy": acc_float,
            "quant_accuracy": acc_q,
            "saturation": {"l1": stats["l1"], "l2": stats["l2"]},
            "accumulator_range": {"l1": stats["z1_range"], "l2": stats["z2_range"]},
            "logit_error_vs_float": logit_err,
            "legacy": legacy,
            "legacy_reproducibility": legacy_check,
        }
        print("  saved")

    (RESULTS / "metrics.json").write_text(json.dumps(metrics, indent=2))
    (RESULTS / "quant_study.json").write_text(json.dumps(study, indent=2))
    print("\nALL DATASETS DONE -> results/phase4/")


if __name__ == "__main__":
    main()
