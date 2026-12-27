# Verification Report

## Method

Independent integer golden model (`golden/model.py`) driving a layered,
harness-driven SystemVerilog testbench. Smallest-first directed edge-value
tests, then ≥1000 random sequences with logged seed, mutation checks, clean
halt + "N/N PASS" + exit 0. Regression re-run after every fix. No hardcoded
expected values. 0-latency and random-latency runs identical.

## Core (rv32im_core)

- Regression: **1467/1467 passed, 0 failed** (logs/core_reg.log)
- Layers L1-L6: ALU directed, loads/stores directed, branches/loops, hazards,
  random programs (≥1000 seeded)
- Mutations: **11/11 detected and reverted** (ALU-ADD, BEQ/BNE/BLT/BGE/BLTU/
  BGEU inverted, CSR-mcycle, JAL-JALR, LB-to-LW, store-sz)
- Verilator `-Wall`: 0 warnings

## Accelerator (top_accelerator)

- TB seed 424242 SPAD_DEPTH=4096: **tests=171080 errors=0 random_sequences=2100 ALL PASS**
- Seeds 1 / 12345 / 999983: ALL PASS
- SPAD_DEPTH=512 sweep: tests=172124 errors=0 ALL PASS
- Mutations: **6/6 detected** (shift-slot cfg[5]->cfg[6], bias-skip, opcode-any,
  clear-acc-off, raw-select-off, waddr-ktile-zero)
- Coverage: line 96.8% (182/188), toggle 76.1%

## End-to-end (Phase 6)

All 24 jobs bit-exact; full 10,000-image accelerated runs per dataset:
| MNIST | 10000 | 10000/10000 | 0.9576 | 14193.47 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |
| FMNIST | 10000 | 10000/10000 | 0.8561 | 14193.25 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |
| KMNIST | 10000 | 10000/10000 | 0.7776 | 14193.33 | 2982.0 | 796.0 | 0.0 | 0.8951 | 994.0 |

Mutation result logs: logs/mutation_results.txt, logs/mutation_accel_results.txt.
