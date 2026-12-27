#!/usr/bin/env python3
"""Export quantized INT8 test images (same formula as Phase 4) for simulation.

The header files under results/phase4/testdata are large; this script reads the
raw IDX files in data/ and applies the documented quantization
    q = clip(round(X * 255) - 128, -128, 127)
Writing raw INT8 bytes plus labels lets the C++ system harness stream batches.
"""
from __future__ import annotations

import argparse
import gzip
import struct
from pathlib import Path

import numpy as np

DATASETS = {
    "mnist": ("mnist_t10k-images-idx3-ubyte.gz", "mnist_t10k-labels-idx1-ubyte.gz"),
    "fmnist": ("fmnist_t10k-images-idx3-ubyte.gz", "fmnist_t10k-labels-idx1-ubyte.gz"),
    "kmnist": ("kmnist_t10k-images-idx3-ubyte.gz", "kmnist_t10k-labels-idx1-ubyte.gz"),
}


def load_images(path: Path) -> np.ndarray:
    with gzip.open(path, "rb") as f:
        magic, n, rows, cols = struct.unpack(">IIII", f.read(16))
        if magic != 2051:
            raise ValueError(f"bad idx magic {magic}")
        buf = f.read(n * rows * cols)
        return np.frombuffer(buf, dtype=np.uint8).reshape(n, rows * cols)


def load_labels(path: Path) -> np.ndarray:
    with gzip.open(path, "rb") as f:
        magic, n = struct.unpack(">II", f.read(8))
        if magic != 2049:
            raise ValueError(f"bad idx magic {magic}")
        return np.frombuffer(f.read(n), dtype=np.uint8)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--dataset", required=True, choices=sorted(DATASETS))
    ap.add_argument("--nimages", type=int, default=10000)
    ap.add_argument("--outdir", default="build/eval")
    args = ap.parse_args()

    repo = Path(__file__).resolve().parents[1]
    img_name, lbl_name = DATASETS[args.dataset]
    x = load_images(repo / "data" / img_name)
    y = load_labels(repo / "data" / lbl_name)
    n = min(args.nimages, len(x))
    xq = np.clip(np.round(x[:n].astype(np.float64)).astype(np.int64) - 128, -128, 127).astype(np.int8)
    out = Path(args.outdir)
    out.mkdir(parents=True, exist_ok=True)
    img_path = out / f"{args.dataset}_images.i8"
    lbl_path = out / f"{args.dataset}_labels.u8"
    img_path.write_bytes(xq.tobytes())
    lbl_path.write_bytes(y[:n].astype(np.uint8).tobytes())
    print(f"wrote {img_path} ({n}x784 INT8) and {lbl_path} ({n} labels)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
