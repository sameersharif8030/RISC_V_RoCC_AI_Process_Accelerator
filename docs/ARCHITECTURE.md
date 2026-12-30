# Architecture

## System

RoCC-clean is a Tier B RISC-V AI coprocessor: an in-order RV32IM host core
(SystemVerilog) with a custom-0 (opcode 0x0B) RoCC port, connected to a unified
8192-word (32 KiB) instruction/data memory and a 4-lane INT8 MAC-array
accelerator.

```
host core (rv32im_core)  <RoCC custom-0>  top_accelerator  <DMA>  unified memory
```

- **rv32im_core**: RV32IM + Zicsr (mcycle/mcycleh/minstret/minstreth), 5-stage
  in-order pipeline with branch/JAL/JALR squash, custom-0 held in EX until
  `rocc_cmd_ready`, custom0 excluded from ALU writeback.
- **top_accelerator**: RoCC command/response handshake, SPAD-backed weight
  resident/reload, MAC array engine, post-process (clamp 0..127), config
  registers CFG[0..15], sticky error on rejected commands.
- **mac_array / mac_pe**: 4 int8 lanes/word little-endian, 33-bit saturating
  accumulator, multi-tile accumulate per output group.
- **scratchpad**: SPAD_DEPTH 4096 words, 2 banks, byte/word DMA access.
- **post_process**: clamp to 0..127, saturated INT32 bias add, arithmetic-shift
  right, raw_buf low-32-bit wrap for debug.

## Memory map (byte addresses, word-aligned)

0x0000..0x7FFF unified image memory. Firmware: code/rodata 0x0000-0x5FFF,
stack top 0x5FF0, inputs 0x6000-0x6FFF, outputs 0x7000-0x7FEF, magic
0x7FF0 (0xD0E0BEEF), cycle counters 0x7FE4/0x7FE8, image records at 0x100
stride 0x100.

## Quantization

Per-layer symmetric INT8 weights, INT32 biases scaled by hidden scale
S_h1 = S_in*S_w1/2^s1, input xq = clip(round((raw/255)*S_in), -128, 127)
with S_in from calibration (127.0 all datasets). Shifts chosen by validation
grid search. See results/phase4/quant_study.json.
