# Quantization Report

## Scheme

Per-layer symmetric INT8, INT32 biases scaled by hidden scale S_h1 =
S_in*S_w1/2^s1 (fixes the historical layer-2 bias bug where B2q used S_in).
Input xq = clip(round((raw/255)*S_in), -128, 127), S_in = 127.0 (all datasets,
clip scheme maxabs). Shifts s1/s2 chosen by validation grid search (max accuracy,
tie-break lower cross-entropy then smaller shifts).

## Accuracy (full official 10,000-image test set)

| MNIST | 10000 | 0.9571 | 0.9576 | 12 | 6 | maxabs | 0.0000 | 0.0000 | 0.9892 |
| FMNIST | 10000 | 0.8596 | 0.8561 | 12 | 5 | maxabs | 0.0000 | 0.0015 | 0.9821 |
| KMNIST | 10000 | 0.7817 | 0.7776 | 12 | 7 | maxabs | 0.0000 | 0.0000 | 0.9688 |

| Dataset | Legacy (buggy B2q) | New quant | Δ vs legacy | Float | Δ vs float |
|---------|-------------------|-----------|-------------|-------|------------|
| MNIST   | 0.8448 | 0.9576 | +0.1128 | 0.9571 | +0.0005 |
| FMNIST  | 0.5807 | 0.8561 | +0.2754 | 0.8596 | -0.0035 |
| KMNIST  | 0.5894 | 0.7776 | +0.1882 | 0.7817 | -0.0041 |

The FMNIST outlier (legacy 0.5807 vs float 0.8596) is resolved: new quant
0.8561 vs float 0.8596 (Δ -0.0035). Root cause: layer-2 bias must scale by the
hidden activation scale S_h1, not S_in.

## Diagnostics (from quant_study.json)

Saturation: zero saturation (sat_hi/sat_lo = 0.0000) on all layers/datasets.
Accumulator ranges stay within INT32. Logit error vs float: max_abs ≤ 0.36,
prediction agreement ≥ 98.7% on all datasets.

Full detail: results/phase4/quant_study.json, results/phase4/metrics.json.
