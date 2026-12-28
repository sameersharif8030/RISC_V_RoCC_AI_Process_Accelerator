# Future Verification Scope (scoping notes — research only)

This document scopes future verification work. No changes are made to `rtl/`,
`fw/`, sim testbench logic, or measured results here; everything below is a
recommendation to be evaluated later. Items that could not be verified are
marked **not verified**.

## (a) riscv-arch-test / riscv-tests vs rv32im_core.sv

### What these test suites require

`riscv-arch-test` and `riscv-tests` are ISA conformance suites for RISC-V cores.
They exercise, among other things:

- **Base integer instructions**: LUI, AUIPC, JAL, JALR, BEQ/BNE/BLT/BGE/BLTU/BGEU,
  LB/LH/LW/LBU/LHU, SB/SH/SW, ADDI/SLTI/SLTIU/XORI/ORI/ANDI/SLLI/SRLI/SRAI,
  ADD/SUB/SLL/SLT/SLTU/XOR/SRL/SRA/OR/AND, LUI.
- **RV32M multiply/divide**: MUL, MULH, MULHSU, MULHU, DIV, DIVU, REM, REMU.
- **CSRs**: `misa` (0x300), `mtvec` (0x304), `mcause` (0x342), `mepc` (0x341),
  `mstatus` (0x300), `mtval` (0x343), `mie`/`mip` (0x304/0x344), cycle/instret
  counters (0xB00/0xB02 and high halves).
- **Traps & exceptions**: `ecall`, `ebreak`, illegal instruction, misaligned
  load/store, instruction/load/store address misaligned, break, interrupt
  handling (machine timer/external/software), `mret`.
- **Memory ordering**: `FENCE`, `FENCE.I`.
- **Signature/tohost**: a `tohost`/`fromhost` mailbox (or a `signature`
  address) that the test harness polls to report pass/fail, plus an entry point
  and trap vector.
- **Privilege modes**: machine mode at minimum; `mstatus` fields (MPP, MPIE, MIE).

### What rv32im_core.sv implements today (read from rtl/rv32im_core.sv)

**Implemented:**
- RV32IM base integer: LUI, AUIPC, JAL, JALR, all six branches, all loads
  (LB/LH/LW/LBU/LHU) and stores (SB/SH/SW), all OP-IMM and OP ALU ops.
- RV32M multiply/divide: MUL, MULH, MULHSU, MULHU, DIV, DIVU, REM, REMU.
- Custom-0 (opcode 0x0B) RoCC command/response port to the accelerator.
- CSRs: `mcycle` (0xB00), `mcycleh` (0xB80), `minstret` (0xB02),
  `minstreth` (0xB82) — read and write via CSRR/CSRRS/CSRRC/CSRRW.
- 3-stage in-order pipeline (IF/ID/EX+MEM/WB), single-issue, x0 hardwired to 0,
  32 GPRs, separate imem/dmem interfaces to unified memory.

**Missing / not implemented:**
- CSRs `misa`, `mtvec`, `mcause`, `mepc`, `mstatus`, `mtval`, `mie`, `mip`.
- Trap/exception instructions: `ecall`, `ebreak` (no trap entry/exit, no `mret`).
- Interrupts (machine timer/external/software) — no interrupt controller,
  no `mie`/`mip`, no `mtvec`-based vectoring.
- Memory ordering: no `FENCE`/`FENCE.I`.
- Misaligned load/store trap handling (word accesses are assumed word-aligned).
- Signature/tohost mailbox — no `tohost`/`fromhost` or `signature` address
  for the harness to read pass/fail.
- Privilege-mode CSRs (`mstatus` MPP/MPIE/MIE).
- `WFI`.

### Effort estimate (plain words)

Adding the missing CSRs and trap machinery is the dominant cost: implement
`misa`, `mtvec`, `mcause`, `mepc`, `mstatus`, `mtval`, wire `ecall`/`ebreak`/
illegal-instruction/misaligned exceptions into a trap entry that saves `mepc`
and `mcause` and jumps via `mtvec`, add `mret`, plus `mie`/`mip` and the three
machine interrupts with priority encoding. That is roughly a 2–4 week RTL +
firmware bring-up effort for one engineer, then porting the RISC-V test
harness (entry point, trap handler, tohost polling, linker script) which is
another 1–2 weeks. The base integer + multiply/divide instructions already
pass, so the conformance gap is almost entirely the CSR/trap/interrupt/tohost
surface. **Not verified** against an actual riscv-tests run (no spike/qemu,
no sby, no Jenkins/ CI for riscv-tests; see BUILD_STATE.md Limitations).

### Missing features list (from rv32im_core.sv)

- CSRs: misa, mtvec, mcause, mepc, mstatus, mtval, mie, mip (not verified).
- Instructions: ecall, ebreak, fence, fence.i, wfi (not verified).
- Trap entry/exit: mret, mepc/mcause/mtval save on exception, mtvec vectoring
  (not verified).
- Interrupts: machine timer/external/software (not verified).
- Misaligned load/store exception (not verified).
- Signature/tohost mailbox for pass/fail reporting (not verified).

---

## (b) SymbiYosys formal check of accelerator command decode / FSM

### Tools needed

- **SymbiYosys (sby)** — MISSING on this host (BUILD_STATE.md: `sby -> MISSING`).
- **Yosys 0.66** — present.
- A formal engine backend (e.g. `yosys-smtbmc` or `aigser`/`boolector`) —
  not checked; part of sby installation.

### Properties worth proving (accelerator, rtl/top_accelerator.sv)

1. **Command decode soundness**: whenever `cmd_accept && !cmd_ok` (a rejected
   command), `error_flag` is set and no state change / no response occurs.
   (RTL: `cmd_reject = cmd_accept && !cmd_ok`, sets sticky error.)
2. **Response handshake safety**: `resp_valid` is asserted only in `ST_RESP`,
   and `resp_ready` completes the handshake exactly once per accepted command.
3. **DMA handshake no deadlock**: `mem_req_valid` only in `ST_LD_RUN` with
   `dma_rem != 0`; `mem_req_ready` honored; every `mem_req_valid && mem_req_ready`
   eventually produces `mem_resp_valid` (under the testbench memory model).
4. **FSM state encoding**: `state` is always one of the 14 enumerated states;
   `state_cycles[state_idx(state)]` increments once per cycle.
5. **Bit-exactness (bounded)**: for a bounded input/weight/biases set, the
   accelerator raw output equals the C++ reference in `sim/tb_top_accelerator.cpp`
   (equivalence check between RTL and reference is the strongest property;
   needs a bounded-unroll or golden-model co-simulation harness — not verified).
6. **Sticky error clears**: CFG index 15 write clears `error_flag` and the FSM
   returns to IDLE/RESP cleanly.

### Rough effort

Writing the sby harness (`.sby` file, `cover`/`assert` properties, initial
constraints for valid command sequences) is roughly 1–2 weeks for one engineer
familiar with SymbiYosys, plus debug time for spurious counterexamples. The
strongest property (#5, bit-exactness vs golden model) is the hardest and
likely needs a bounded model or co-simulation stub; the simpler FSM/decode
properties (#1–#4) are tractable first steps. **Not verified**: sby is not
installed, so no formal property has been written or proven.

---

## (c) Ranked recommendation

1. **(Highest priority) riscv-arch-test / riscv-tests conformance for rv32im_core.**
   The core already implements RV32IM + mul/div + RoCC custom-0, so the
   conformance gap is bounded to CSRs, traps, interrupts, FENCE, and the
   tohost mailbox. This gives the most credibility per effort because it is an
   external, standardized suite. Estimate: ~3–6 weeks (one engineer) including
   harness porting. **Not verified** (no spike/qemu/sby locally).

2. **(Medium) SymbiYosys formal check of accelerator FSM + command decode
   (properties #1–#4).** These are finite, self-contained, and do not need a
   golden model. Good first formal target once sby is installed. Estimate:
   ~1–2 weeks. Bit-exactness (#5) deferred to a later bounded/golden-model
   effort. **Not verified** (sby missing).

3. **(Lower) Full bit-exact formal equivalence vs the C++ golden model.**
   Highest assurance but highest effort; needs sby + a bounded/co-sim harness.
   Defer until (1) and (2) are in place. **Not verified**.

Items marked **not verified**: riscv-tests conformance run, sby installation,
any formal property proof, spike/qemu architectural reference comparison. These
require tooling not present on this host (see BUILD_STATE.md Limitations).
