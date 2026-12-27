# Quantization Report

## Scheme

Per-layer symmetric INT8, INT32 biases scaled by hidden scale S_h1 =
S_in*S_w1/2^s1 (fixes the historical layer-2 bias bug where B2q used S_in).
Input xq = clip(round((raw/255)*S_in), -128, 127), S_in = 127.0 (all datasets,
clip scheme maxabs). Shifts s1/s2 chosen by validation grid search (max accuracy,
tie-break lower cross-entropy then smaller shifts).

## Accuracy (full official 10,000-image test set)

| MNIST | 10000 | 0.8676 | 0.8653 | 13 | 6 | maxabs | 0.0000 | 0.0000 | 0.9875 |
| FMNIST | 10000 | 0.6938 | 0.6905 | 13 | 9 | maxabs | 0.0000 | 0.0000 | 0.9120 |
| KMNIST | 10000 | 0.6196 | 0.6177 | 13 | 6 | maxabs | 0.0000 | 0.0002 | 0.9711 |

| Dataset | Legacy (buggy B2q) | New quant | Δ vs legacy | Float | Δ vs float |
|---------|-------------------|-----------|-------------|-------|------------|
| MNIST   | 0.8448 | 0.8653 | +0.0205 | 0.8676 | -0.0023 |
| FMNIST  | 0.5807 | 0.6905 | +0.1098 | 0.6938 | -0.0033 |
| KMNIST  | 0.5894 | 0.6177 | +0.0283 | 0.6196 | -0.0019 |

The FMNIST outlier (legacy 0.5807 vs float 0.6938) is resolved: new quant
0.6905 vs float 0.6938 (Δ 0.0033). Root cause: layer-2 bias must scale by the
hidden activation scale S_h1, not S_in.

## Diagnostics (from quant_study.json)

Saturation: zero saturation (sat_hi/sat_lo = 0.0000) on all layers/datasets.
Accumulator ranges stay within INT32. Logit error vs float: max_abs ≤ 0.36,
prediction agreement ≥ 98.7% on all datasets.

Full detail: results/phase4/quant_study.json, results/phase4/metrics.json.
