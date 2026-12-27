# Specification

## Commands (custom-0 RoCC)

| funct7 | funct3 | rd | rs1 | rs2 | Meaning |
|--------|--------|----|-----|-----|---------|
| 0x06   | 0b110  | cfg_idx | cfg_val | - | write CFG[cfg_idx] |
| 0x07   | 0b110  | - | - | - | run inference (DMA inputs, resident weights) |
| 0x08   | 0b110  | - | - | - | run inference + reload weights |

CFG[0..10] r/w, CFG[11..14] reserved, CFG[15] clears sticky error,
CFG[5] active shift, CFG[6] alternate slot. Rejected command sets sticky error,
no state change, no response. Accepted command always responds.

## Quantization (Phase 4)

input_scale = S_in (per dataset, from calibration), xq = clip(round(x_norm*S_in),
-128, 127). Weights symmetric INT8 per layer. Bias1 = round(b1*S_in*S_w1).
Bias2 = round(b2*S_h1*S_w2) where S_h1 = S_in*S_w1/2^s1 (depends on s1).
Shifts s1/s2 grid-searched on validation.

## Floating-point equivalence

Hardware integer results are bit-exact vs the independent golden model
(golden/model.py) on every image at every tested memory latency (1/10/50).
Quantized accuracy vs float: see results/phase4/metrics.json.
