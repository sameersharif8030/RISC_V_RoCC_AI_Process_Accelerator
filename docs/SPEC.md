# Specification

## Commands (custom-0 RoCC, opcode 0x0B)

| funct7 | funct3 (xd,xs1,xs2) | rd | rs1 | rs2 | Meaning |
|--------|---------------------|----|-----|-----|---------|
| 0x00   | 0b011               | -  | cfg_idx | cfg_val | write CFG[cfg_idx] |
| 0x01   | 0b011               | -  | mem_addr | {len[31:16], spad_dst[15:0]} | LD_W: DMA weights mem->SPAD |
| 0x02   | 0b011               | -  | mem_addr | {len[31:16], spad_dst[15:0]} | LD_A: DMA activations mem->SPAD |
| 0x03   | 0b011               | -  | in_spad | {w_spad[31:16], out_spad[15:0]} | EXEC: run inference |
| 0x04   | 0b110               | rd | col_idx | - | READ: read output column col_idx |
| 0x05   | 0b011               | -  | col_idx | bias | BIAS_WR: write bias[col_idx] |
| 0x06   | 0b110               | rd | perf_idx | - | PERF_RD: read perf counter perf_idx |

funct3 = {xd, xs1, xs2} operand-valid flags, validated per command.
CFG[0..15]: 0 input_base, 1 weight_base, 2 output_base, 3 K, 4 N,
5 active post-process shift, 6 alternate shift slot, 7..10 software/reserved,
11..14 reserved (read 0), 15 sticky error (write any value to clear).
Rejected command sets sticky error, no state change, no response. Accepted
command always responds. DMA addresses must be word-aligned; DMA length must
fit the scratchpad; EXEC K and N must be nonzero (0/0 is a safe no-op).

## Quantization (Phase 4)

input_scale = S_in (per dataset, from calibration), xq = clip(round(x_norm*S_in),
-128, 127). Weights symmetric INT8 per layer. Bias1 = round(b1*S_in*S_w1).
Bias2 = round(b2*S_h1*S_w2) where S_h1 = S_in*S_w1/2^s1 (depends on s1).
Shifts s1/s2 grid-searched on validation.

## Floating-point equivalence

Hardware integer results are bit-exact vs the independent golden model
(golden/model.py) on every image at every tested memory latency (1/10/50).
Quantized accuracy vs float: see results/phase4/metrics.json.
