<p align="center"><img src="assets/readme/hero.svg" width="100%" alt="rocc-clean: RISC-V RoCC-style INT8 AI accelerator"></p>

<p align="center">
  <a href="https://github.com/sameersharif8030/RISC_V_RoCC_AI_Process_Accelerator/actions/workflows/ci.yml"><img src="https://github.com/sameersharif8030/RISC_V_RoCC_AI_Process_Accelerator/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
</p>

A RoCC-style INT8 accelerator (4×4 MAC array, scratchpad, DMA) beside a custom RV32IM core, running 784→16→10 networks. **Bit-exact with the Python quantized golden model on 10,000 images per dataset. All performance figures come from simulation.**

<p align="center"><img src="assets/readme/link.svg" width="100%" alt=""></p>
<p align="center"><img src="assets/readme/s-results.svg" width="100%" alt="Results"></p>

The hardware accuracy equals the quantized accuracy on all three datasets.

| Dataset | Float acc | Quant acc | Δ (quant − float) | Bit-exact |
|---|---|---|---|---|
| MNIST | 0.9571 | 0.9576 | +0.0005 | 10,000 / 10,000 |
| Fashion-MNIST | 0.8596 | 0.8561 | −0.0035 | 10,000 / 10,000 |
| KMNIST | 0.7817 | 0.7776 | −0.0041 | 10,000 / 10,000 |

<p align="center"><img src="assets/readme/speedup.svg" width="100%" alt="10.17x at latency 1, 8.34x at latency 10, 6.90x at latency 50"></p>
<p align="center"><img src="assets/readme/cycles.svg" width="100%" alt="Cycle breakdown per image"></p>

Speedup compares firmware cycles per image with a CPU-only run of the same network (1,000 images). Latency is memory latency in cycles. The figures assume the weights stay in the scratchpad between images; reloading them for every image takes 18,204 cycles at latency 1.

<p align="center"><img src="assets/readme/link.svg" width="100%" alt=""></p>
<p align="center"><img src="assets/readme/s-arch.svg" width="100%" alt="Architecture"></p>
<p align="center"><img src="assets/readme/architecture.svg" width="100%" alt="CPU, decoder, DMA and scratchpad, MAC array, post-processing and memory"></p>

<details><summary><b>Accelerator controller states</b></summary>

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

<p align="center"><img src="assets/readme/link.svg" width="100%" alt=""></p>
<p align="center"><img src="assets/readme/s-isa.svg" width="100%" alt="Instructions"></p>

All commands use the RISC-V `custom-0` opcode (`0x0B`); `funct7` selects the command.

| funct7 | Command | Purpose |
|---|---|---|
| `0x00` | CFG | Write a configuration register |
| `0x01` | LD_W | DMA weights into the scratchpad |
| `0x02` | LD_A | DMA activations into the scratchpad |
| `0x03` | EXEC | Run the matrix-vector operation |
| `0x04` | READ | Read an output |
| `0x05` | BIAS_WR | Write a column bias |
| `0x06` | PERF_RD | Read a performance counter |

<p align="center"><img src="assets/readme/link.svg" width="100%" alt=""></p>
<p align="center"><img src="assets/readme/s-physical.svg" width="100%" alt="Physical design"></p>

Sky130A, LibreLane, third attempt, post-route, with a **reduced 64×32 scratchpad** (the design default is 4096×32).

| Item | Result |
|---|---|
| Die area | 732,647 µm² |
| Power (nominal corner, estimated) | 69.85 mW |
| DRC and LVS | Clear |
| **Timing** | **Not closed**: setup fails at slow corners, hold fails at all corners |

Details: [PPA report](PPA_REPORT.md) and [physical design notes](docs/PHYSICAL_DESIGN.md).

<p align="center"><img src="assets/readme/link.svg" width="100%" alt=""></p>
<p align="center"><img src="assets/readme/s-run.svg" width="100%" alt="Reproduce"></p>

```bash
make lint     # static checks
make test     # core and accelerator regressions
make synth    # Yosys synthesis
make eval     # end-to-end evaluation (needs data/)
make report   # regenerate reports from results/
```

| Folder | Contents |
|---|---|
| `rtl/` | SystemVerilog design |
| `sim/` | Verilator testbenches and regressions |
| `fw/`, `sw/` | Firmware and RoCC driver |
| `python/`, `golden/` | Training and golden model |
| `tools/` | Evaluation and report scripts |
| `results/` | Measured data |

<p align="center"><img src="assets/readme/link.svg" width="100%" alt=""></p>
<p align="center"><img src="assets/readme/s-limits.svg" width="100%" alt="Limitations"></p>

- Simulation results only; no FPGA or silicon measurements.
- Timing does not close, so no maximum frequency or energy per image is claimed.
- Small fully connected networks only.

See [limitations and future work](LIMITATIONS_AND_FUTURE_WORK.md) and the [license](LICENSE).
