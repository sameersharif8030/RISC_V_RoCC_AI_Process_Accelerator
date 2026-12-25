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
| `SPAD_DEPTH` | 1024 | Scratchpad depth in 32-bit words |
| `XLEN` | 32 | Host core register width |

Derived:
- `SPAD_ADDR_W = $clog2(SPAD_DEPTH)` — width of every scratchpad address/length field.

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

Any other `{xd,xs1,xs2}` for a given command, or any command with `funct7` outside 0x00..0x06, is **rejected**.

## 5. Operand packing

Scratchpad addresses and lengths are `SPAD_ADDR_W` bits, derived from `SPAD_DEPTH` via `$clog2`. Memory addresses are byte addresses, word-aligned (low 2 bits must be 0).

### LD_W / LD_A packing (rs2)
```
rs2[31:16] = length  (number of 32-bit words to transfer, SPAD_ADDR_W bits used)
rs2[15:0]  = spad destination address (SPAD_ADDR_W bits used)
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

Index | Name | Meaning
------|------|--------
0 | `CFG_INPUT_BASE` | memory byte base of input vector
1 | `CFG_WEIGHT_BASE` | memory byte base of weight matrix
2 | `CFG_OUTPUT_BASE` | memory byte base for output
3 | `CFG_K` | input features (K)
4 | `CFG_N` | output features (N)
5 | `CFG_SHIFT1` | post-process arithmetic shift for layer 1
6 | `CFG_SHIFT2` | post-process arithmetic shift for layer 2
7 | `CFG_TILE_K` | tile K dimension for EXEC tiling
8 | `CFG_SCRATCH_W` | scratchpad region for weights
9 | `CFG_SCRATCH_A` | scratchpad region for activations
10 | `CFG_SCRATCH_O` | scratchpad region for outputs
11..15 | reserved | reads return 0, writes ignored

## 7. Memory map (host memory, accessed by DMA)

The DMA reads from host memory through the mem port. Layout is set by the driver via CFG:

- input vector at `CFG_INPUT_BASE`, K bytes (INT8)
- weight matrix at `CFG_WEIGHT_BASE`, N x K bytes (row-major, INT8)
- output at `CFG_OUTPUT_BASE`, N bytes (INT8)

The accelerator DMA only performs reads from memory for LD_W/LD_A; results are written to the output buffer in the accelerator and read back via READ, or the driver may DMA them out. For this design the accelerator writes outputs to its own output buffer; READ returns them through the response path (and the driver stores to memory).

## 8. Scratchpad

- Dual bank, single clock, synchronous read, write-through.
- Depth `SPAD_DEPTH` words of 32 bits.
- Every address/length field is `SPAD_ADDR_W = $clog2(SPAD_DEPTH)` bits.
- **Elaboration-time guard:** if `SPAD_ADDR_W` exceeds the instruction field width used to carry a spad address/length, elaboration fails with `$error`. No silent overflow.
- Maximum supported depth: bounded by the field width (16 bits in the rs2 packing above => up to 65536 words); with SPAD_DEPTH=1024, `SPAD_ADDR_W=10`.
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
1. Bias add: `acc + bias[col]` (INT32 + INT32, computed in 33-bit-safe intermediate)
2. Arithmetic right shift by `shift` (defined rounding: floor toward negative infinity, i.e. standard arithmetic shift)
3. ReLU: `max(0, x)`
4. INT8 saturation: clamp to [-128, 127]

Bias applied exactly once, before the final tile of a multi-tile accumulation (handled by the FSM's `clear_acc`/preserve semantics).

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
1. `total_busy_cycles` — cycles the accelerator is not IDLE
2. `dma_cycles` — cycles spent waiting on/servicing the mem port
3. `mac_cycles` — cycles the MAC array is computing
4. `stall_cycles` — cycles stalled on mem backpressure or resp backpressure
5. `commands_retired` — number of commands completed
6. `dma_words_moved` — number of 32-bit words transferred by DMA

All counters saturate at 2^32-1 rather than wrapping silently.

## 14. Error handling

- Sticky `error_flag`: set on any rejected command (wrong opcode, malformed funct3, out-of-range spad addr/length, misaligned mem addr, accumulator overflow).
- Readable via PERF_RD / a dedicated status select.
- Once set, remains set until cleared by a CFG to the status/clear index (index 15).
- Rejected commands change no architectural state.

## 15. Reset-anywhere behavior

Asserting reset mid-DMA, mid-EXEC, or mid-READ returns the accelerator cleanly to IDLE with no stale state: FSM reset, counters unaffected (they are hardware counters, but in-flight ops abort), error flag preserved (it is sticky across reset? No — reset clears error flag too; software re-checks after init). After reset, the accelerator accepts new commands.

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
- Arithmetic shift rounding = floor toward negative infinity (standard `>>` on two's complement INT32).
- num_words==0 and k_len==0 defined as safe no-ops.
- Bias applied exactly once before the final tile.
