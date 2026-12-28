# Paper Draft (working title)

## A RoCC-Style INT8 AI Coprocessor for RISC-V: Design, Quantization, and Evaluation

### Abstract

We present rocc-clean, a Tier B RISC-V RoCC-style INT8 AI coprocessor pairing an
in-order, custom RV32IM host core with a RoCC-style custom-0 (opcode 0x0B) port
driving a 4-lane INT8 MAC-array accelerator. The host is a purpose-built RV32IM
core (not a Rocket SoC). The design is verified bit-exact against an independent
integer golden model across RTL, firmware, and full 10,000-image MNIST/FMNIST/
KMNIST evaluation, with 0 lint warnings, 0 errors, 0 latches, and all injected
mutations detected (9 detected; 11 detected). Quantized accuracy matches float
within 0.0041 across datasets, resolving a layer-2 bias-scaling bug.
Measured speedup vs the scalar RV32IM baseline on a 1000-image subset is
10.17x at unit memory latency, 8.34x at latency 10, and
6.90x at latency 50 (per-latency scalar baselines). Real PPA is
UNMEASURED pending Sky130/OpenLane/OpenROAD/OpenSTA acquisition.

### Results

Quantized vs float accuracy (10k test set): MNIST
0.9576/0.9571,
FMNIST 0.8561/0.8596,
KMNIST 0.7776/0.7817.
Hardware (accelerator) accuracy matches the quantized python model exactly on
all three datasets. Accelerator cycles/sample ≈ 11050 at
latency 1 (weight-resident); MAC-state cycles/sample ≈ 796;
0 stalls; MACs/cycle ≈ 1.150. DMA ≈
2982 cycles/sample and 994 words/sample.

Speedup vs scalar (1000-image subset, bit-exact both, per-latency scalar
baseline from results/phase6/derived.json):

| Latency | Scalar cycles/sample | Accel cycles/sample | Speedup | Images |
|---------|----------------------|---------------------|---------|--------|
| 1 | 112390 | 11050 | 10.17x | 1000 |
| 10 | 170350 | 20414 | 8.34x | 1000 |
| 50 | 427950 | 62034 | 6.90x | 1000 |

Per-FSM-state cycle breakdown (MNIST, latency 1, 10,000 images; source:
results/phase6/mnist_accel_lat1_n10000.json, cycles.state_cycles_per_sample):

| State | Cycles/sample | % of busy |
|-------|---------------|------------|
| idle | 809.2 | n/a (outside busy) |
| resp | 52.2 | 0.5% |
| ld_run | 994.0 | 9.7% |
| ld_wait | 1988.0 | 19.4% |
| ex_clear | 7.0 | 0.1% |
| ex_rd_in | 789.0 | 7.7% |
| ex_cap_in | 796.0 | 7.8% |
| ex_rd_w | 0.0 | 0.0% |
| ex_cap_w | 3184.0 | 31.1% |
| ex_mac_load | 796.0 | 7.8% |
| ex_mac_run | 796.0 | 7.8% |
| ex_next | 796.0 | 7.8% |
| ex_pp | 35.0 | 0.3% |
| ex_write | 7.0 | 0.1% |

### Test and mutation counts (trace to logs/)

- Core regression: 1467 tests, 0 failed
  (logs/core_reg.log, written by `make test`).
- Accelerator regression: 171106 tests, 0 errors, 4 seeds
  (424242 / 1 / 12345 / 999983) (logs/accel_reg.log, written by `make test`).
- Core mutations: 11 detected (logs/mutation_results.txt).
- Accelerator mutations: 9 detected (logs/mutation_accel_results.txt).
- Yosys synthesis: 0 errors, 0 latches on all 7 modules + top
  (results/phase7/synth_full_*.log).

### Status

- Coverage: line 96.8% (182/188), toggle 76.1% (results/phase3/coverage_summary.txt).
- Real PPA: UNMEASURED (Sky130/OpenLane/OpenROAD/OpenSTA absent; 3 attempts
  logged; see PPA_REPORT.md). [CITATION NEEDED] for any mm²/mW/fmax claim.
- Formal verification (SymbiYosys): not run — sby/SymbiYosys not installed
  [CITATION NEEDED] for any formal-correctness claim.
- riscv-arch-test / riscv-tests conformance: not run [CITATION NEEDED].
- Spike/qemu architectural reference: not available; host core verified against
  a Python/C integer-level model [CITATION NEEDED] for ISA conformance.

### Scope

Speedup figures are measured on a 1000-image subset (1000 images per dataset)
comparing the accelerator to a scalar RV32IM reference, both bit-exact. The
full 10,000-image end-to-end runs (MNIST/FMNIST/KMNIST) are bit-exact and used
for accuracy and cycles/sample; they are not the speedup comparison scope.
