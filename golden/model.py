# docs/SPEC.md supplement — none. This is the golden model header comment location.
# File: golden/model.py
"""
Independent integer-exact golden model for the RoCC INT8 AI coprocessor.

Written strictly from docs/SPEC.md. No RTL logic copied here; no golden-model
logic copied into RTL. Any disagreement is resolved by re-reading the spec and
fixing whichever side is wrong (or fixing the spec, logged as a decision).

Arithmetic (INT8 x INT8 -> INT32 accumulate; post-process):
  acc[n]   += (int32)input[k] * (int32)weight[n][k]
  v         = sat_int32(acc[n] + bias[n])   (33-bit intermediate, saturating)
  v         = v >> shift                    (arithmetic shift, floor toward -inf)
  v         = max(v, 0)                     (ReLU)
  v         = clamp(v, -128, 127)           (INT8 saturation; range is 0..127)
  out[n]    = (int8)v
"""

from __future__ import annotations

import json
from dataclasses import dataclass

import numpy as np

INT8_MIN = -128
INT8_MAX = 127
INT32_MIN = -(2**31)
INT32_MAX = 2**31 - 1


def sat8(v: int) -> int:
    """INT8 saturation clamp."""
    return max(INT8_MIN, min(INT8_MAX, v))


def shift_arith_floor(v: int, s: int) -> int:
    """Arithmetic right shift with floor-toward-negative-infinity rounding.

    On two's complement this is exactly Python's `v >> s` for negative v
    (Python shifts toward negative infinity already).
    """
    if s < 0:
        raise ValueError("shift must be >= 0")
    return v >> s


def sat_int32(v: int) -> int:
    """Saturating conversion of a 33-bit signed intermediate to int32."""
    if v < INT32_MIN:
        return INT32_MIN
    if v > INT32_MAX:
        return INT32_MAX
    return v


def post_process(acc: int, bias: int, shift: int) -> int:
    """Fused post-process for a single output element. Returns INT8."""
    # 33-bit-safe intermediate, saturated to the int32 range (matches RTL).
    v = sat_int32(acc + bias)
    v = shift_arith_floor(v, shift)
    v = max(v, 0)  # ReLU
    v = sat8(v)  # INT8 saturation
    return v


@dataclass
class LayerParams:
    weights: np.ndarray  # shape (N, K), int8
    bias: np.ndarray     # shape (N,), int32
    shift: int           # int, >= 0


def mac_tile(x: np.ndarray, w: np.ndarray, acc: np.ndarray | None = None) -> np.ndarray:
    """One MAC-tile op: acc += x @ w.T (int8 x int8 -> int32 accumulate).

    x: (K,) int8
    w: (N, K) int8
    acc: (N,) int32 or None (zeros if None)
    Returns (N,) int32.
    """
    x = x.astype(np.int32)
    w = w.astype(np.int32)
    tile = x @ w.T  # (N,) int32
    if acc is None:
        acc = np.zeros(w.shape[0], dtype=np.int32)
    acc = acc + tile
    return acc


def infer(images: np.ndarray, params: list[LayerParams]) -> tuple[np.ndarray, np.ndarray]:
    """Full integer-exact inference.

    images: (B, 784) int8
    params: [LayerParams(layer1), LayerParams(layer2)]

    Returns:
      logits: (B, 10) int32  (pre-activation of final layer? here the final
               layer IS the post-processed INT8 output; we return the int32
               acc+bias before final saturation as "logits" for comparison,
               plus the final int8 predictions.)
      preds:  (B,) int64
    """
    # Layer 1: 784 -> 16
    x = images.astype(np.int32)  # (B, 784)
    w1 = params[0].weights.astype(np.int32)  # (16, 784)
    acc1 = x @ w1.T  # (B, 16) int32
    acc1 = acc1 + params[0].bias.astype(np.int32)
    # ReLU + shift before saturating to feed layer 2 as int8
    h = shift_arith_floor_vec(acc1, params[0].shift)
    h = np.maximum(h, 0)
    h = np.clip(h, INT8_MIN, INT8_MAX).astype(np.int8)

    # Layer 2: 16 -> 10
    w2 = params[1].weights.astype(np.int32)  # (10, 16)
    acc2 = h.astype(np.int32) @ w2.T  # (B, 10) int32
    acc2 = acc2 + params[1].bias.astype(np.int32)
    logits = acc2  # int32 logits (pre-final-saturation) for comparison
    out = np.clip(shift_arith_floor_vec(acc2, params[1].shift), 0, None)
    out = np.clip(out, INT8_MIN, INT8_MAX).astype(np.int8)
    preds = out.argmax(axis=1)
    return logits, preds


def shift_arith_floor_vec(v: np.ndarray, s: int) -> np.ndarray:
    return np.right_shift(v.astype(np.int64), s).astype(np.int32)


def quantize_layer(
    w_float: np.ndarray,
    b_float: np.ndarray | None,
    activation_max: float | None = None,
) -> LayerParams:
    """Quantize a float layer to symmetric INT8 weights + INT32 bias + shift.

    shift chosen by search against a validation proxy (max-abs clipping here;
    the full calibration study is in the quantization report).
    """
    w = np.asarray(w_float, dtype=np.float64)
    w_abs_max = float(np.max(np.abs(w))) if w.size else 1.0
    if w_abs_max == 0:
        w_abs_max = 1.0
    w_scale = 127.0 / w_abs_max
    w_q = np.clip(np.round(w * w_scale), INT8_MIN, INT8_MAX).astype(np.int8)

    if b_float is None:
        b_q = np.zeros(w.shape[0], dtype=np.int32)
    else:
        b = np.asarray(b_float, dtype=np.float64)
        b_q = np.clip(np.round(b), INT32_MIN, INT32_MAX).astype(np.int32)

    # Choose shift for activations: simple heuristic = floor(log2(max|act|/127))
    # refined by search in the calibration study.
    if activation_max is None or activation_max <= 0:
        shift = 0
    else:
        shift = max(0, int(np.floor(np.log2(activation_max / 127.0))))

    return LayerParams(weights=w_q, bias=b_q, shift=shift)


def save_params(path: str, params: list[LayerParams], metadata: dict) -> None:
    payload = {
        "metadata": metadata,
        "layers": [
            {
                "weights": p.weights.tolist(),
                "bias": p.bias.tolist(),
                "shift": int(p.shift),
            }
            for p in params
        ],
    }
    with open(path, "w") as f:
        json.dump(payload, f)


def load_params(path: str) -> list[LayerParams]:
    with open(path) as f:
        payload = json.load(f)
    layers = []
    for l in payload["layers"]:
        layers.append(
            LayerParams(
                weights=np.asarray(l["weights"], dtype=np.int8),
                bias=np.asarray(l["bias"], dtype=np.int32),
                shift=int(l["shift"]),
            )
        )
    return layers


def reference_inference(
    images: np.ndarray, labels: np.ndarray, params: list[LayerParams]
) -> dict:
    """Run integer-exact inference and return metrics + per-image logits/preds."""
    logits, preds = infer(images, params)
    accuracy = float(np.mean(preds == labels))
    per_image = []
    for i in range(len(images)):
        per_image.append(
            {
                "index": int(i),
                "label": int(labels[i]),
                "pred": int(preds[i]),
                "logits": [int(x) for x in logits[i]],
                "correct": bool(preds[i] == labels[i]),
            }
        )
    return {
        "n": len(images),
        "accuracy": accuracy,
        "correct": int(np.sum(preds == labels)),
        "per_image": per_image,
    }


# ---------------- self-test ----------------

def _selftest() -> None:
    # Hand-computed MAC tile
    x = np.array([1, -2, 3, -4], dtype=np.int8)
    w = np.array([[1, 2, 3, 4], [-1, -2, -3, -4]], dtype=np.int8)
    acc = mac_tile(x, w)
    expected = np.array([1*1 + (-2)*2 + 3*3 + (-4)*4,
                         1*(-1) + (-2)*(-2) + 3*(-3) + (-4)*(-4)], dtype=np.int32)
    assert np.array_equal(acc, expected), f"mac_tile mismatch: {acc} vs {expected}"

    # Accumulate preserves
    acc2 = mac_tile(x, w, acc=acc)
    assert np.array_equal(acc2, acc + expected), "accumulate mismatch"

    # Saturation bounds
    assert sat8(127) == 127
    assert sat8(128) == 127
    assert sat8(-128) == -128
    assert sat8(-129) == -128
    assert sat8(0) == 0

    # Shift floor toward -inf
    assert shift_arith_floor(-5, 1) == -3  # floor(-2.5) = -3
    assert shift_arith_floor(5, 1) == 2
    assert shift_arith_floor(-8, 3) == -1

    # Post-process
    assert post_process(100, 10, 1) == sat8((100 + 10) >> 1)  # 55
    assert post_process(-200, 0, 2) == 0  # ReLU kills negative
    assert post_process(500, 0, 0) == 127  # saturate

    # Commutativity of tile order: splitting K into tiles then summing == full
    rng = np.random.default_rng(0)
    K = 20
    N = 5
    x = rng.integers(-128, 128, size=K, dtype=np.int8)
    w = rng.integers(-128, 128, size=(N, K), dtype=np.int8)
    full = mac_tile(x, w)
    # split K in half
    acc_a = mac_tile(x[: K // 2], w[:, : K // 2])
    acc_b = mac_tile(x[K // 2 :], w[:, K // 2 :])
    assert np.array_equal(acc_a + acc_b, full), "tile-order commutativity failed"

    print("golden model self-test: ALL PASS")


if __name__ == "__main__":
    _selftest()
