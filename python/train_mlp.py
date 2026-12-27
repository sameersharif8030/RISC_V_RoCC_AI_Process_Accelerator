#!/usr/bin/env python3
# Phase 4: Train 784->16->10 INT8 MLP with numpy only, quantize, export.
# Outputs to results/phase4/:
#   params/mnist.json, fmnist.json, kmnist.json  (quantized int8 params)
#   data/mnist_test.h, fmnist_test.h, kmnist_test.h (packed test images + labels)
#   metrics.json (float accuracy + quantized accuracy per dataset)
# Seeds logged for reproducibility.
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
from model import LayerParams, infer, shift_arith_floor_vec

RESULTS = REPO / "results" / "phase4"
PARAMS = RESULTS / "params"
TESTDATA = RESULTS / "testdata"
for d in (PARAMS, TESTDATA):
    d.mkdir(parents=True, exist_ok=True)

SEED = 20261226
rng = np.random.default_rng(SEED)

# ---------------- IDX loading ----------------
def load_idx_images(path: Path) -> np.ndarray:
    with gzip.open(path, "rb") as f:
        magic, n, rows, cols = struct.unpack(">IIII", f.read(16))
        if magic != 2051:
            raise ValueError(f"bad idx image magic {magic}")
        buf = f.read(n * rows * cols)
        data = np.frombuffer(buf, dtype=np.uint8).reshape(n, rows * cols).astype(np.float64)
    return data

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
def relu(x):
    return np.maximum(x, 0)

def relu_grad(x):
    return (x > 0).astype(x.dtype)

def train(X, y, H=16, epochs=40, lr=0.3, lr_decay=0.97, l2=1e-4, seed=SEED):
    """2-layer MLP: X@W1+b1 -> ReLU -> @W2+b2 -> softmax. Cross-entropy loss."""
    n, d = X.shape
    K = 10
    rng2 = np.random.default_rng(seed)
    W1 = rng2.normal(0, math.sqrt(2.0/d), size=(d, H)).astype(np.float64)
    b1 = np.zeros(H, dtype=np.float64)
    W2 = rng2.normal(0, math.sqrt(2.0/H), size=(H, K)).astype(np.float64)
    b2 = np.zeros(K, dtype=np.float64)
    Y = np.eye(K)[y.astype(int)]

    for ep in range(epochs):
        # forward
        z1 = X @ W1 + b1
        a1 = relu(z1)
        z2 = a1 @ W2 + b2
        # stable softmax
        z2s = z2 - z2.max(axis=1, keepdims=True)
        e = np.exp(z2s)
        p = e / e.sum(axis=1, keepdims=True)
        # backward
        dz2 = (p - Y) / n
        dW2 = a1.T @ dz2 + 2*l2*W2
        db2 = dz2.sum(axis=0)
        da1 = dz2 @ W2.T
        dz1 = da1 * relu_grad(z1)
        dW1 = X.T @ dz1 + 2*l2*W1
        db1 = dz1.sum(axis=0)
        W1 -= lr * dW1; b1 -= lr * db1; W2 -= lr * dW2; b2 -= lr * db2
        lr *= lr_decay
    return W1, b1, W2, b2

def accuracy_float(X, y, W1, b1, W2, b2):
    z1 = relu(X @ W1 + b1)
    z2 = z1 @ W2 + b2
    pred = z2.argmax(axis=1)
    return float((pred == y).mean())

# ---------------- Quantization + calibration study ----------------
def calibrate_shift(X_acts, target_max=127.0, shifts=range(8)):
    """Choose activation shift that minimizes saturation while keeping range."""
    best = None
    for s in shifts:
        scaled = np.right_shift(X_acts.astype(np.int64), s).astype(np.int64)
        sat_hi = float((scaled >= 127).mean())
        sat_lo = float((scaled <= -128).mean())
        # prefer shifts with low saturation but use most of range
        maxabs = float(np.max(np.abs(scaled))) if scaled.size else 0.0
        score = sat_hi + sat_lo + abs(maxabs - target_max) / target_max
        if best is None or score < best[0]:
            best = (score, s, sat_hi, sat_lo, maxabs)
    return best  # (score, shift, sat_hi, sat_lo, maxabs)

def quantize_model(W1, b1, W2, b2, X_calib, y_calib, X_val, y_val):
    """Quantize both layers with proper scale factors, chosen by validation search.

    Hardware: acc = sum(int8(x) * int8(w)) then post_process(acc + bias, shift).
    We choose scales so the INT32 accumulator stays in range and shifts bring
    (acc + bias) back to INT8 range for the next layer.

    input_q  = clip(round(X * S_in), -128, 127)   # symmetric int8
    weight_q = clip(round(W * S_w), -128, 127)
    bias_q   = round(b * S_in * S_w)
    out      = post_process(acc + bias_q, shift)  -> int8 for next layer

    Scales are set by max-abs normalization; shifts are grid-searched on validation.
    """
    # ---------- scales by max-abs ----------
    x_abs_max = float(np.max(np.abs(X_calib))) if X_calib.size else 1.0
    S_in = 127.0 / x_abs_max if x_abs_max > 0 else 1.0

    w1_f = np.asarray(W1, dtype=np.float64)      # (784, 16) = (K, N)
    w1_abs_max = float(np.max(np.abs(w1_f))) if w1_f.size else 1.0
    S_w1 = 127.0 / w1_abs_max if w1_abs_max > 0 else 1.0
    W1q = np.clip(np.round(w1_f * S_w1), -128, 127).astype(np.int8).T   # (16,784)
    B1q = np.clip(np.round(np.asarray(b1, dtype=np.float64) * S_in * S_w1), -(2**31), 2**31-1).astype(np.int32)

    w2_f = np.asarray(W2, dtype=np.float64)      # (16, 10)
    w2_abs_max = float(np.max(np.abs(w2_f))) if w2_f.size else 1.0
    S_w2 = 127.0 / w2_abs_max if w2_abs_max > 0 else 1.0
    W2q = np.clip(np.round(w2_f * S_w2), -128, 127).astype(np.int8).T   # (10,16)
    B2q = np.clip(np.round(np.asarray(b2, dtype=np.float64) * S_in * S_w2), -(2**31), 2**31-1).astype(np.int32)

    # ---------- shift search on validation ----------
    Xcal_q = np.clip(np.round(X_calib * S_in), -128, 127).astype(np.int64)
    Xval_q = np.clip(np.round(X_val * S_in), -128, 127).astype(np.int64)

    acc1_q = Xcal_q @ W1q.T                       # product scale (int64, no overflow)
    acc1_b = acc1_q + B1q.astype(np.int64)
    acc1v_q = Xval_q @ W1q.T
    acc1v_b = acc1v_q + B1q.astype(np.int64)

    best = None  # (val_acc, s1, s2)
    for s1 in range(25):
        h1 = np.clip(shift_arith_floor_vec(acc1_b, s1), 0, None)
        h1 = np.clip(h1, -128, 127).astype(np.int64)
        h1v = np.clip(shift_arith_floor_vec(acc1v_b, s1), 0, None)
        h1v = np.clip(h1v, -128, 127).astype(np.int64)

        acc2v_b = h1v @ W2q.T + B2q.astype(np.int64)

        for s2 in range(25):
            outv = np.clip(shift_arith_floor_vec(acc2v_b, s2), 0, None)
            outv = np.clip(outv, -128, 127).astype(np.int8)
            pred = outv.argmax(axis=1)
            acc = float((pred == y_val).mean())
            if best is None or acc > best[0]:
                best = (acc, s1, s2)

    (val_acc, s1, s2) = best
    return {
        "W1q": W1q, "B1q": B1q, "W2q": W2q, "B2q": B2q,
        "shift1": int(s1), "shift2": int(s2),
        "S_in": float(S_in), "S_w1": float(S_w1), "S_w2": float(S_w2),
        "val_acc": float(val_acc),
        "cal": {
            "l1": {"shift": int(s1)},
            "l2": {"shift": int(s2)},
        },
    }

def evaluate_quantized(X_test, y_test, W1q, B1q, W2q, B2q, s1, s2, S_in):
    """Run golden-model integer inference; return accuracy + logits."""
    # Scale input [0,1] -> int8 using the same S_in used in quantization.
    Xq = np.clip(np.round(X_test * S_in), -128, 127).astype(np.int8)
    params = [LayerParams(weights=W1q, bias=B1q, shift=int(s1)),
              LayerParams(weights=W2q, bias=B2q, shift=int(s2))]
    logits, preds = infer(Xq, params)
    acc = float((preds == y_test).mean())
    return acc, logits, preds

def pack_test_header(Xq, y_test, name, outpath):
    """Pack already-quantized INT8 test images and labels into a C header."""
    n, d = Xq.shape
    Xq = np.asarray(Xq, dtype=np.int8)
    lines = [f"// {name} test set: {n} images x {d} pixels, generated by train_mlp.py seed={SEED}",
             f"#define {name.upper()}_N {n}",
             f"#define {name.upper()}_DIM {d}",
             f"static const int8_t {name}_test_img[{n}*{d}] = {{"]
    flat = Xq.reshape(-1)
    for i in range(0, len(flat), 12):
        lines.append("    " + ", ".join(str(int(x)) for x in flat[i:i+12]) + ",")
    lines.append("};")
    lines.append(f"static const int8_t {name}_test_lbl[{n}] = {{")
    for i in range(0, n, 12):
        lines.append("    " + ", ".join(str(int(x)) for x in y_test[i:i+12]) + ",")
    lines.append("};")
    outpath.write_text("\n".join(lines) + "\n")

# ---------------- main ----------------
def main():
    metrics = {"seed": SEED, "datasets": {}}
    for name, paths in DATASETS.items():
        print(f"=== {name} ===")
        Xtr = load_idx_images(paths["train_img"]) / 255.0
        ytr = load_idx_labels(paths["train_lbl"])
        Xte = load_idx_images(paths["test_img"]) / 255.0
        yte = load_idx_labels(paths["test_lbl"])
        print(f"  train {Xtr.shape} test {Xte.shape}")

        # float train
        W1, b1, W2, b2 = train(Xtr, ytr, H=16, epochs=50, lr=0.4, lr_decay=0.975, l2=1e-4, seed=SEED)
        acc_float = accuracy_float(Xte, yte, W1, b1, W2, b2)
        print(f"  float test accuracy: {acc_float:.4f}")

        # quantize (use first 1000 train as calibration, last 1000 as validation)
        q = quantize_model(W1, b1, W2, b2, Xtr[:1000], ytr[:1000], Xtr[-1000:], ytr[-1000:])
        acc_q, _logits, _preds = evaluate_quantized(Xte, yte,
                                                    q["W1q"], q["B1q"], q["W2q"], q["B2q"],
                                                    q["shift1"], q["shift2"], q["S_in"])
        print(f"  quantized test accuracy: {acc_q:.4f}  shifts l1={q['shift1']} l2={q['shift2']}")

        # save params
        payload = {
            "dataset": name,
            "seed": SEED,
            "input_scale": float(q["S_in"]),
            "float_accuracy": acc_float,
            "quant_accuracy": acc_q,
            "calibration": q["cal"],
            "layers": [
                {"weights": q["W1q"].tolist(), "bias": q["B1q"].tolist(), "shift": q["shift1"]},
                {"weights": q["W2q"].tolist(), "bias": q["B2q"].tolist(), "shift": q["shift2"]},
            ],
        }
        (PARAMS / f"{name}.json").write_text(json.dumps(payload, indent=1))

        # save test data header using the same input quantization as evaluate_quantized
        Xq = np.clip(np.round(Xte * q["S_in"]), -128, 127).astype(np.int8)
        pack_test_header(Xq, yte, name, TESTDATA / f"{name}_test.h")

        metrics["datasets"][name] = {
            "n_test": len(yte),
            "float_accuracy": acc_float,
            "quant_accuracy": acc_q,
            "shift1": q["shift1"],
            "shift2": q["shift2"],
        }
        print("  saved")

    (RESULTS / "metrics.json").write_text(json.dumps(metrics, indent=2))
    print("\nALL DATASETS DONE -> results/phase4/")

if __name__ == "__main__":
    main()
