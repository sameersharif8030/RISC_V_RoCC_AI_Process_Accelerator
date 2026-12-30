# rocc-clean — RISC-V RoCC INT8 AI Coprocessor

[RISC-V RoCC-style INT8 AI coprocessor (Tier B)](https://github.com/sameersharif8030/RISC_V_RoCC_AI_Process_Accelerator):
a flat RV32IM host core with a custom-0 RoCC port driving a 4×4 INT8 MAC
array accelerator with scratchpad, DMA and post-processing. Verified
bit-exact across RTL, firmware, and full 10,000-image end-to-end evaluation.

![](https://img.shields.io/badge/verilator-0.66-00FFAA?logo=verilator&logoColor=black)
![](https://img.shields.io/badge/yosys-0.66-1e1e2e?logoColor=white)
![](https://img.shields.io/badge/license-MIT-00FFAA?logo=opensource&logoColor=black)

---

## ⚡ Key Metrics (verified)

| Metric | Value |
|--------|-------|
| **Accuracy** | MNIST 0.9576 · FMNIST 0.8561 · KMNIST 0.7776 |
| **Speedup vs scalar** | 10.17x @lat1 · 8.34x @lat10 · 6.90x @lat50 |
| **Cycles / sample** | 11,049.7 (latency 1) |
| **DMA / sample** | 2,982 |
| **MAC / sample** | 796 |
| **Other accel / sample** | 6,458.5 |
| **PPA (OpenLane attempt 3)** | Die area 732,647 μm² · Power 69.85 mW |
| **DRC / LVS** | Clear (0 errors) |
| **Timing** | Meets FF corners at nom_tt; ss corner violations documented |

---

## 📐 Architecture (Mermaid diagram)

<details><summary>Click to expand architecture diagram</summary>

```
flowchart TD
    subgraph HOST[RV32IM Host Core]
        direction TB
        P[Program Counter] --> A[ALU & Register File] --> B[CSRs: mcycle, minstret]
        B --> C[Custom-0 RoCC Interface (opcode 0x0B)]
    end

    subgraph ACC[Top_Accelerator]
        direction TB
        D[RoCC Command Decode] --> E[FSM: 14 states]
        E --> F[Scratchpad SPAD (4096×32)]
        E --> G[4×4 INT8 MAC Array]
        E --> H[Post-Process (shift/bias)]
        E --> I[DMA Engine]
    end

    subgraph DMA[DMA & Memory]
        direction TB
        J[Weight DMA: mem → SPAD] --> F
        K[Activation DMA: mem → SPAD] --> F
        L[Output Read Port] --> G
    end

    C -->|cmd_valid/cmd_ready| D
    D -->|funct7/funct3| E
    F -->|spad_rdata| G
    G -->|accumulate| H
    H -->|output_col| L
    C -->|resp_valid/ready| Host

    style Host fill:#1e1e2f,stroke:#9c9ea7,stroke-width:2px,color:#ffffff
    style ACC fill:#1e1e2f,stroke:#9c9ea7,stroke-width:2px
    style DMA fill:#2d2d3e,stroke:#9c9ea7,stroke-width:2px
```

</details>

---

## 📊 Results (bit-exact 10,000-image evaluation)

| Dataset | Hardware acc | Quant acc | Δ (float−quant) | Shift1 | Shift2 | Clip |
|---------|-------------|-----------|-----------------|--------|--------|------|
| **MNIST** | 0.9576 | 0.9571 | **+0.0005** | 12 | 6 | maxabs |
| **FMNIST** | 0.8561 | 0.8596 | **−0.0035** | 12 | 5 | maxabs |
| **KMNIST** | 0.7776 | 0.7817 | **−0.0041** | 12 | 7 | maxabs |

| Dataset | Cycles/sample | DMA/sample | MAC/sample | MACs/cycle (E2E) | Speedup @lat1 | Speedup @lat10 | Speedup @lat50 |
|---------|--------------|-----------|-----------|------------------|---------------|----------------|----------------|
| **MNIST** | 11,049.7 | 2,982 | 796 | 1.150 | **10.17x** | 8.34x | 6.90x |
| **FMNIST** | 11,049.5 | 2,982 | 796 | 1.150 | **10.17x** | 8.34x | 6.90x |
| **KMNIST** | 11,049.6 | 2,982 | 796 | 1.150 | **10.17x** | 8.34x | 6.90x |

*All 10,000/10,000 images bit-exact on all three datasets.*

---

## 📦 Reproduce

```
make lint       # verilator -Wall, g++ -Wall -Wextra -Werror, ruff, shellcheck — 0 warnings
make test       # core regression (1467/1467) + accelerator regression (171,106 tests, 0 errors)
make synth      # yosys generic synthesis, 0 errors/0 latches on all modules
make eval       # phase 6 end-to-end evaluation (needs data/)
make report     # regenerate all docs from results/
```

See `docs/PHYSICAL_DESIGN.md` for measured PPA details and `LIMITATIONS_AND_FUTURE_WORK.md`
for known gaps.

---

## 📁 Repository Structure (highlights)

- `rtl/` — 7 Verilog/SV modules (total 2,016 lines)
- `sim/` — Verilator testbenches + regression scripts
- `python/` — Eval orchestrator + result generators
- `results/` — 10,000-image evaluation data (summary.csv, derived.json)
- `docs/` — PPA report, spec, architecture diagrams, future work
- `fw/` — Firmware: MLP accelerator + scalar reference
- `tools/` — Audit scripts, eval orchestrators

## 🛠️ Build & Verify (all from repo root)

| Command | What it verifies |
|---------|-----------------|
| `make lint` | Verilator -Wall 0 warnings on all modules; g++ strict compile; ruff/shellcheck clean |
| `make test` | Core regression (1467 tests) + accelerator regression (171,106 tests, 4 seeds) |
| `make synth` | Yosys synthesis: 0 errors, 0 latches on all 7 modules/top |
| `make eval` | Full 10,000-image bit-exact evaluation on MNIST/FMNIST/KMNIST |
| `make report` | Regenerate all docs from results/ (PPA, performance, quantitative) |

---

## 🛠️ Citation & Attribution

This project is part of a 4th-year VLSI major project. All quantified claims are
traceable to log files and result files in the `results/` directory. No AI-generated
estimates are presented as measured results.

[GitHub](https://github.com/sameersharif8030/RISC_V_RoCC_AI_Process_Accelerator)
· [Tag v2.1](https://github.com/sameersharif8030/RISC_V_RoCC_AI_Process_Accelerator/tags)
· [PPA_REPORT.md](docs/PHYSICAL_DESIGN.md)

---
*Generated from results/ — all numbers from measured evaluation, not AI estimates.*