<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-lightt.png"><img src="assets/readme/hero-darkk.png" width="100%" alt="RoCC AI MAC CoProcessor: RISC-V RoCC-style INT8 accelerator"></picture>

<p align="right"><a href="https://github.com/sameersharif8030/RISC_V_RoCC_AI_Process_Accelerator/actions/workflows/ci.yml"><img src="https://github.com/sameersharif8030/RISC_V_RoCC_AI_Process_Accelerator/actions/workflows/ci.yml/badge.svg" alt="CI"></a></p>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/spec-light.svg"><img src="assets/readme/spec-dark.svg" width="100%" alt="RV32IM, 4x4 INT8, 32 KiB memory and 16 KiB scratchpad"></picture>

<p align="center"><a href="#results"><picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/nav-results-light.svg"><img src="assets/readme/nav-results-dark.svg" width="16%" alt="results"></picture></a><a href="#architecture"><picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/nav-architecture-light.svg"><img src="assets/readme/nav-architecture-dark.svg" width="16%" alt="architecture"></picture></a><a href="#isa"><picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/nav-isa-light.svg"><img src="assets/readme/nav-isa-dark.svg" width="16%" alt="isa"></picture></a><a href="#verification"><picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/nav-verification-light.svg"><img src="assets/readme/nav-verification-dark.svg" width="16%" alt="verification"></picture></a><a href="#run"><picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/nav-run-light.svg"><img src="assets/readme/nav-run-dark.svg" width="16%" alt="run"></picture></a><a href="#limitations"><picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/nav-limitations-light.svg"><img src="assets/readme/nav-limitations-dark.svg" width="16%" alt="limitations"></picture></a></p>

A RoCC-style INT8 accelerator (4×4 MAC array, scratchpad, DMA) beside a custom RV32IM core, running 784→16→10 networks. **Bit-exact with the Python quantized golden model on 10,000 images per dataset. All performance figures come from simulation.**

<a id="results"></a>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/h-results-light.svg"><img src="assets/readme/h-results-dark.svg" width="100%" alt="Results"></picture>

| Dataset | Float acc | Quant acc | Δ (quant − float) | Bit-exact |
|---|---|---|---|---|
| MNIST | 0.9571 | 0.9576 | +0.0005 | 10,000 / 10,000 |
| Fashion-MNIST | 0.8596 | 0.8561 | −0.0035 | 10,000 / 10,000 |
| KMNIST | 0.7817 | 0.7776 | −0.0041 | 10,000 / 10,000 |

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/speedup-light.svg"><img src="assets/readme/speedup-dark.svg" width="100%" alt="Speedup 10.17x, 8.34x, 6.90x at memory latency 1, 10, 50"></picture>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/cycles-light.svg"><img src="assets/readme/cycles-dark.svg" width="100%" alt="Cycle breakdown per image"></picture>

Speedup compares firmware cycles per image with a CPU-only run of the same network (1,000 images). Latency is memory latency in cycles. The figures assume weights stay in the scratchpad.

<a id="architecture"></a>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/h-architecture-light.svg"><img src="assets/readme/h-architecture-dark.svg" width="100%" alt="Architecture"></picture>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/architecture-light.svg"><img src="assets/readme/architecture-dark.svg" width="100%" alt="Block diagram"></picture>

| Block | RTL file |
|---|---|
| RV32IM core | [`rtl/rv32im_core.sv`](rtl/rv32im_core.sv) |
| Decode, FSM, DMA | [`rtl/top_accelerator.sv`](rtl/top_accelerator.sv) |
| Scratchpad | [`rtl/scratchpad.sv`](rtl/scratchpad.sv) |
| 4×4 MAC array | [`rtl/mac_array.sv`](rtl/mac_array.sv), [`rtl/mac_pe.sv`](rtl/mac_pe.sv) |
| Post-process | [`rtl/post_process.sv`](rtl/post_process.sv) |
| Memory and integration | [`rtl/top.sv`](rtl/top.sv) |

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/scratchpad-light.svg"><img src="assets/readme/scratchpad-dark.svg" width="100%" alt="Scratchpad memory map"></picture>

<details><summary><b>Controller states</b></summary>

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> RESP : other commands
    IDLE --> LD_RUN : load
    LD_RUN --> LD_WAIT
    LD_WAIT --> LD_RUN : more words
    LD_WAIT --> RESP : done
    IDLE --> EX_CLEAR : execute
    EX_CLEAR --> EX_CAP_IN
    EX_CAP_IN --> EX_CAP_W
    EX_CAP_W --> EX_CAP_W : more weights
    EX_CAP_W --> EX_MAC_LOAD
    EX_MAC_LOAD --> EX_MAC_RUN
    EX_MAC_RUN --> EX_NEXT
    EX_NEXT --> EX_RD_IN : more inputs
    EX_RD_IN --> EX_CAP_IN
    EX_NEXT --> EX_PP : inputs done
    EX_PP --> EX_WRITE
    EX_WRITE --> EX_CLEAR : more outputs
    EX_WRITE --> RESP : done
    RESP --> IDLE
```

</details>

<a id="isa"></a>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/h-isa-light.svg"><img src="assets/readme/h-isa-dark.svg" width="100%" alt="ISA and opcodes"></picture>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/isa-light.svg"><img src="assets/readme/isa-dark.svg" width="100%" alt="custom-0 R-type instruction fields"></picture>

<details><summary><b>Opcode table</b></summary>

| funct7 | Command | Purpose |
|---|---|---|
| `0x00` | CFG | Write a configuration register |
| `0x01` | LD_W | DMA weights into the scratchpad |
| `0x02` | LD_A | DMA activations into the scratchpad |
| `0x03` | EXEC | Run the matrix-vector operation |
| `0x04` | READ | Read an output |
| `0x05` | BIAS_WR | Write a column bias |
| `0x06` | PERF_RD | Read a performance counter |

</details>

<a id="verification"></a>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/h-verification-light.svg"><img src="assets/readme/h-verification-dark.svg" width="100%" alt="Verification"></picture>

**`BIT-EXACT 30,000 / 30,000`** · **`CORE 1467 / 1467`** · **`ACCEL 171,106 tests, 0 errors`**

<details><summary><b>Receipts and commands</b></summary>

- [Verification report](VERIFICATION_REPORT.md)
- [Evaluation data](results/phase6/summary.csv)
- [Verilator waveform](docs/img/waveform.svg)

```bash
make lint
make test
```

</details>

<a id="run"></a>

<picture><source media="(prefers-color-scheme: light)" srcset="assets/readme/h-run-light.svg"><img src="assets/readme/h-run-dark.svg" width="100%" alt="Run and synthesis"></picture>

```bash
make synth    # Yosys synthesis
make eval     # end-to-end evaluation (needs data/)
make report   # regenerate reports from results/
```

Sky130A, LibreLane, post-route, with a **reduced 64×32 scratchpad** (design default 4096×32):

| Item | Result |
|---|---|
| Die area | 732,647 µm² |
| Power (nominal corner, estimated) | 69.85 mW |
| DRC and LVS | Clear |
| **Timing** | **Not closed**: setup fails at slow corners, hold fails at all corners |

Details: [PPA report](PPA_REPORT.md), [physical design notes](docs/PHYSICAL_DESIGN.md).

<!-- Layout capture slot: add the KLayout image here when ready. -->

<a id="limitations"></a>

### Limitations

- Simulation only; no FPGA or silicon measurements.
- Timing does not close, so no maximum frequency or energy per image is claimed.
- Small fully connected networks only.

[Limitations and future work](LIMITATIONS_AND_FUTURE_WORK.md) · [License](LICENSE)
