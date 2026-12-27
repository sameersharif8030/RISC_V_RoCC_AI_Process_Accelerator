# docs/SPEC.md — RoCC INT8 AI Coprocessor Specification

## 1. Overview

A tightly coupled RISC-V RoCC-style INT8 AI coprocessor attached to an in-order RV32IM host core through a custom-0 (opcode `0x0B`) command/response interface. The accelerator performs integer matrix operations for a 784 -> 16 -> 10 MLP (MNIST / Fashion-MNIST / KMNIST inference).

All arithmetic is integer. The design is single-clock, synchronous reset, no clock-domain crossing.

## 2. Parameters

| Parameter | Default | Meaning |
|---|---|---|
| `ARRAY_N` | 4 | MAC array dimension (ARRAY_N x ARRAY_N output-stationary PEs) |
| `DATA_W` | 8 | INT8 data width |
| `ACC_W` | 32 | Accumulator width (INT32) |
| `SPAD_DEPTH` | 4096 | Scratchpad depth in 32-bit words (default; 16 KiB) |
| `XLEN` | 32 | Host core register width |

Derived:
- `SPAD_ADDR_W = $clog2(SPAD_DEPTH)` — internal scratchpad address width (must be <= 16).

## 3. Block diagram

```
                 custom-0 (opcode 0x0B)                  mem port (DMA)
   +----------------+                        +----------------------+
   |   RV32IM host  |<-- inst/rs1/rs2 ------->|  Command decode      |
   |   (mcycle,     |     resp rd/data        |  (opcode/funct3 chk) |
   |    minstret)   |                         +----------+-----------+
   +----------------+                                   |
                                                       v
                                          +-----------------------------+
                                          |      top_accelerator        |
                                          |  +---------------------+    |
                                          |  |  Config registers   |    |
                                          |  |  FSM + error flag   |    |
                                          |  |  Perf counters      |    |
                                          |  +----------+----------+    |
                                          |             |               |
                                          |  +----------v----------+    |
                                          |  |    DMA fetch engine  |---|--> mem req/resp
                                          |  +----------+----------+    |
                                          |             |               |
                                          v             v               v
                                    +-----------+  +-----------+  +-----------+
                                    | scratchpad|  | MAC array |  | post-proc |
                                    | (dual bank)| |  NxN      |  | bias/shift|
                                    +-----------+  +-----------+  +-----------+
                                                              |
                                                          resp data -> host
```

## 4. Instruction set (custom-0, opcode `0x0B`)

Custom-0 is an R-type instruction:

```
31      25 24      20 19      15 14     12 11      7 6      0
+---------+---------+---------+---------+---------+---------+
| funct7  | rs2     | rs1     | funct3  | rd      | opcode  |
+---------+---------+---------+---------+---------+---------+
  cmd                         {xd,xs1,xs2}
```

- `opcode` must equal `0x0B` (checked inside the accelerator RTL; any other value is ignored and changes no state).
- `funct7[6:0]` = command.
- `funct3[2:0]` = `{xd, xs1, xs2}` operand-valid flags.
- `rs1`, `rs2` = operand data (XLEN bits each).
- `rd` = response destination register.

### 4.1 Commands (funct7)

| funct7 | Mnemonic | Purpose |
|---|---|---|
| 0x00 | CFG | Write a config register (rs1 = index, rs2 = value) |
| 0x01 | LD_W | DMA load weights from memory into scratchpad |
| 0x02 | LD_A | DMA load activations/inputs from memory into scratchpad |
| 0x03 | EXEC | Run a MAC tile (input stationary x weight stationary) |
| 0x04 | READ | Read accelerator output (to resp data or memory) |
| 0x05 | BIAS_WR | Write one per-column INT32 bias value |
| 0x06 | PERF_RD | Read a perf counter into the response path |

### 4.2 funct3 `{xd, xs1, xs2}` validation per command

Each command requires a specific `{xd, xs1, xs2}` pattern. A malformed pattern is rejected: state unchanged, sticky error flag set, response not asserted. Required patterns:

| Command | xd | xs1 | xs2 | Meaning |
|---|---|---|---|---|
| CFG | 0 | 1 | 1 | rs1 = cfg index, rs2 = cfg value |
| LD_W | 0 | 1 | 1 | rs1 = mem src addr, rs2 = packed {len, spad dst} |
| LD_A | 0 | 1 | 1 | rs1 = mem src addr, rs2 = packed {len, spad dst} |
| EXEC | 0 | 1 | 1 | rs1 = input spad addr, rs2 = packed {w spad addr, out spad addr} |
| READ | 1 | 1 | 0 | rs1 = src select, rd = response dest |
| BIAS_WR | 0 | 1 | 1 | rs1 = column index, rs2 = INT32 bias value |
| PERF_RD | 1 | 1 | 0 | rs1 = counter select, rd = response dest |

Any other `{xd,xs1,xs2}` for a given command, or any command with `funct7` outside 0x00..0x06, or any command whose operand range check fails (section 4.3), is **rejected**: no architectural state changes, the sticky error flag is set, and **no response is emitted**. Every accepted command produces exactly one response (CFG/BIAS_WR/LD/EXEC acknowledge with data 0; READ/PERF_RD return their selected value).

## 5. Operand packing

Scratchpad addresses and lengths are validated as 16-bit command fields (`rs2[31:16]` length, `rs2[15:0]` destination / weight / output address; `rs1` input or memory address). Internally the RTL slices them to `SPAD_ADDR_W = $clog2(SPAD_DEPTH)` bits only after the range check in section 4.3 proves they fit. Memory addresses are byte addresses, word-aligned (low 2 bits must be 0).

### LD_W / LD_A packing (rs2)
```
rs2[31:16] = length  (number of 32-bit words to transfer, 16-bit field validated against SPAD_DEPTH)
rs2[15:0]  = spad destination address (16-bit field validated against SPAD_DEPTH)
```
- `length == 0` is a defined safe no-op (DMA does nothing, command retires, no error).
- Address+length must not exceed `SPAD_DEPTH`; out-of-range is rejected with the sticky error flag.
- `mem src addr` (rs1) must be word-aligned; misaligned is rejected.

### EXEC packing (rs2)
```
rs2[31:16] = weight spad address
rs2[15:0]  = output spad address
```
rs1 = input spad address. K (input features) and N (output features) come from config registers.

### BIAS_WR
rs1 = column index [0..N-1], rs2 = INT32 bias value.

### PERF_RD / READ
rs1 = select index, rd = response register destination.

## 6. Configuration registers (CFG)

All CFG accesses are word-wide registers. Indices 0..10 are readable and writable; a CFG command returns the **old** value in the response. Indices 11..14 are reserved: reads return 0, writes are ignored (the command is still accepted and acknowledged). Index 15 is a status/clear latch: a write clears the sticky error flag; it reads 0 and stores nothing.

Index | Name | Meaning
------|------|--------
0 | `CFG_INPUT_BASE` | software bookkeeping (not read by hardware)
1 | `CFG_WEIGHT_BASE` | software bookkeeping (not read by hardware)
2 | `CFG_OUTPUT_BASE` | software bookkeeping (not read by hardware)
3 | `CFG_K` | active input features K (used by EXEC validation/arithmetic)
4 | `CFG_N` | active output features N (used by EXEC/READ validation)
5 | `CFG_SHIFT` | active post-process arithmetic shift (sampled by EXEC)
6 | `CFG_SHIFT_ALT` | alternate shift slot; readable/writable, never auto-selected
7 | `CFG_TILE_K` | software bookkeeping (not read by hardware)
8 | `CFG_SCRATCH_W` | software bookkeeping (not read by hardware)
9 | `CFG_SCRATCH_A` | software bookkeeping (not read by hardware)
10 | `CFG_SCRATCH_O` | software bookkeeping (not read by hardware)
11..14 | reserved | reads return 0, writes ignored
15 | `CFG_CLEAR_ERROR` | write clears sticky error; reads 0

## 7. Memory map (host memory, accessed by DMA)

The accelerator memory port is read-only DMA driven by LD_W/LD_A. The memory addresses are carried directly in the command operands: LD_W/LD_A `rs1` is the byte source address; EXEC reads input and weight data from the scratchpad. CFG[0..2] are software bookkeeping only and are not dereferenced by hardware.

- LD_A source: activation/input bytes, packed 4 INT8 lanes per 32-bit word, `ceil(K/4)` words (little-endian byte lanes).
- LD_W source: N weight rows, each row packed into `ceil(K/4)` words, row-major over output columns.
- EXEC output: `ceil(N/4)` packed output words are written to the output scratchpad address given in `rs2[15:0]`, and the same results populate `out_buf`/`raw_buf` for READ. The DMA never writes host memory; the host/driver reads results via READ and stores them with ordinary stores.

## 8. Scratchpad

- Dual bank, single clock, synchronous read, write-through.
- Depth `SPAD_DEPTH` words of 32 bits; default 4096 (16 KiB), enough to hold the full 784->16->10 weight set (3136 + 40 words) plus input/output buffers.
- Address/length fields occupy 16 bits in the command encoding. Internal addresses use `SPAD_ADDR_W = $clog2(SPAD_DEPTH)` bits and are range-checked before truncation.
- **Elaboration-time guard:** `SPAD_ADDR_W <= 16` (i.e. `SPAD_DEPTH <= 65536`), else elaboration fails with `$error`. No silent overflow.
- Maximum supported depth is 65536 words (16-bit fields).
- Out-of-range scratchpad requests (address or address+length > SPAD_DEPTH) are rejected: no state change, sticky error flag set.

The scratchpad is written so a vendor SRAM macro can be swapped in behind a wrapper; the behavioral model is a register array. Wrapper interface: `spad_addr`, `spad_wdata`, `spad_we`, `spad_rdata`.

## 9. MAC array

- Output-stationary `ARRAY_N x ARRAY_N` grid of INT8 MAC PEs.
- Each PE: `acc = acc + (int32)a * (int32)b`, int8 x int8 -> int32 accumulate into ACC_W.
- `clear_acc` resets the accumulator to 0 before a tile.
- Inputs stream across rows; weights stationary (or streamed per the dataflow); partial sums accumulate down columns.
- Peak MACs/cycle = ARRAY_N x ARRAY_N = 16 (for ARRAY_N=4).
- Accumulator never silently wraps: bounded to ACC_W; overflow beyond ACC_W is an error condition (flagged).

## 10. Post-processing

Fused, per output element:
1. Bias add: `acc + bias[col]` computed in a 33-bit-safe intermediate and saturated to signed INT32 (`INT32_MIN..INT32_MAX`) before the shift
2. Arithmetic right shift by `shift` (defined rounding: floor toward negative infinity, i.e. standard arithmetic shift)
3. ReLU: `max(0, x)`
4. INT8 saturation: clamp to [0, 127] (production range after ReLU is 0..127)

MAC accumulation and bias addition are separate stages in this implementation: the MAC array accumulates only the dot product for all K tiles (accumulator cleared per output group), then the post-process stage adds the per-column INT32 bias once per output element. The bias is therefore applied exactly once per output and never accumulated. `raw_buf` stores the low 32 bits of `acc + bias` (two's-complement wrap) for debugging; `out_buf` stores the post-processed result from the saturated 33-bit add as a signed 8-bit value (0..127).

## 11. DMA fetch engine

- Word-aligned, one outstanding request at a time.
- Correct handling of memory response latency and `mem_req_ready` backpressure.
- `mem_resp_valid` may arrive any number of cycles after `mem_req_valid`; the engine stalls cleanly.
- Counts DMA cycles and DMA words moved in perf counters.

## 12. Response path

- `resp_valid` / `resp_ready` handshake with backpressure.
- A command that produces a response (READ, PERF_RD, BIAS_WR ack, CFG ack) asserts `resp_valid` with `resp_rd` and `resp_data`.
- The host consumes when `resp_ready` is high. Results are identical regardless of `resp_ready` latency.

## 13. Performance counters (hardware, independent of host mcycle)

Readable via PERF_RD:
1. `total_busy_cycles` — cycles the accelerator is not IDLE (DMA + EXEC + response state)
2. `dma_cycles` — cycles in LD_RUN or LD_WAIT (memory request/handshake and response wait)
3. `mac_cycles` — cycles in EX_MAC_RUN (MAC array computing)
4. `stall_cycles` — cycles where a DMA request or response transfer was held off by `mem_req_ready=0` or `resp_ready=0`
5. `commands_retired` — accepted commands whose response handshake completed
6. `dma_words_moved` — number of DMA response words written into the scratchpad
7. `error` — sticky error flag (selector 6, not a counter)

All counters saturate at 2^32-1 rather than wrapping silently.

## 14. Error handling

- Sticky `error_flag`: set on any rejected command (wrong opcode, malformed funct3, out-of-range spad addr/length, misaligned mem addr, accumulator overflow).
- Readable via PERF_RD / a dedicated status select.
- Once set, remains set until cleared by a CFG write to index 15 (`CFG_CLEAR_ERROR`).
- Readable through `PERF_RD` selector 6 (bit 0). CFG[15] reads 0.
- Rejected commands change no architectural state, update no perf counters except the sticky error flag, and emit no response. Accepted commands (including zero-length DMA, `K==0`/`N==0` EXEC, reserved CFG reads, and zero-load writing outputs) do not set the error flag.

## 15. Reset-anywhere behavior

Asserting synchronous reset mid-DMA, mid-EXEC, or mid-READ returns the accelerator cleanly to IDLE with no stale state: FSM returns to IDLE, all config registers, bias/output buffers, scratchpad contents and perf counters reset, and the sticky error flag is cleared. In-flight DMA/EXEC operations abort and produce no response. After reset the accelerator accepts new commands normally.

## 16. Arithmetic definition (integer-exact)

MAC: `acc[k][n] += (int32_t)input[k] * (int32_t)weight[n][k]` (INT8 x INT8 -> INT32).

Post-process per output `n`:
```
v = acc[n]                      // INT32
v = v + bias[n]                 // INT32, 33-bit safe intermediate
v = v >> shift                  // arithmetic right shift (floor toward -inf)
v = max(v, 0)                   // ReLU
v = clamp(v, -128, 127)         // INT8 saturation
out[n] = (int8)v
```

## 17. Bit-exactness requirement

For every evaluated image: RTL/firmware predictions AND logits must match the Python integer reference with exact equality (no tolerance).

## 18. Elaboration-time guards

- `SPAD_ADDR_W <= 16` (fits rs2 address/length fields), else `$error` at elaboration.
- Document maximum SPAD_DEPTH (65536 words with 16-bit fields) and out-of-range behavior (reject + error flag).

## 19. Ambiguity resolutions (Decisions)

- D1 (carried from BUILD_STATE): Tier B host core.
- D2 (carried): numpy-only training.
- Arithmetic shift rounding = floor toward negative infinity (standard `>>>` on two's complement INT32).
- `length == 0` (zero-word DMA) and `K == 0` or `N == 0` (EXEC) are safe no-ops that still respond.
- Bias is added once per output in the post-process stage (not accumulated).
- Output clamp is `[0, 127]` after ReLU; accelerators/read paths sign-extend the int8 result to XLEN.
- READ selector bit 4 selects raw `acc+bias` (int32); bits 3:0 select the column. Unused upper bits are rejected.
- Reserved CFG indices 11..14 read 0 / ignore writes; CFG[15] only clears the sticky error flag.
- Perf snapshot reads themselves are accepted commands and increment `commands_retired` when their responses retire.
- Rejected commands emit no response; the host/driver must not depend on a response for a rejected command.
