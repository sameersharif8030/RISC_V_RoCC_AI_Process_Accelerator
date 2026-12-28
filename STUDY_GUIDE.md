# Study Guide

## How to reproduce everything

1. `make lint` — Verilator `-Wall` (0 warnings), g++ `-Wall -Wextra -Werror`,
   ruff (0 findings), shellcheck (0 findings).
2. `make test` — core regression 1467/1467, accelerator 171106 tests, 0 errors,
   4 seeds.
3. `make synth` — Yosys generic synthesis, 0 errors/0 latches.
4. `make fw` — rebuild firmware for mnist/fmnist/kmnist.
5. `make eval` — Phase 6 end-to-end evaluation (requires data/ IDX files).
6. `make report` — regenerate all docs from results/.

## Key numbers

- Quantized accuracy: MNIST 0.9576 (float 0.9571), FMNIST 0.8561 (float 0.8596),
  KMNIST 0.7776 (float 0.7817).
- Cycles/sample (latency 1): ≈11050. MAC-state cycles/sample: 796. Speedup vs scalar ≈10.17x.
- Core: 1467 tests, 11 mutations. Accelerator: 171106 tests, 0 errors, 9 mutations.
- Yosys: 0 errors, 0 latches, top LTP 2817 levels.

## Where things live

- rtl/ — SystemVerilog RTL
- sim/ — Verilator testbenches + Python test drivers
- fw/ — bare-metal firmware + runtime
- sw/ — RoCC driver header
- python/ — MLP training/quantization
- golden/ — independent integer golden model
- tools/ — eval data export, phase-6 runner, report generator
- results/phase4/ — params, float_params, testdata, metrics, quant_study
- results/phase6/ — per-job JSON, summary.csv, derived.json
- results/phase7/ — synth stats, LTP, PPA attempt logs
- docs/SPEC.md, docs/ARCHITECTURE.md, docs/PHYSICAL_DESIGN.md
