// rocc_driver.h — C driver for the custom-0 (opcode 0x0B) RoCC INT8 accelerator.
//
// Provides inline-asm wrappers for CFG, LD_W, LD_A, EXEC, READ, BIAS_WR and
// PERF_RD. Every DMA address is validated as a 32-bit word-aligned address
// derived from uintptr_t, so the header is safe on both RV32 and RV64 hosts
// (no silent pointer truncation). Scratchpad addresses/lengths are checked
// against ROCC_SPAD_DEPTH (must match the RTL elaboration parameter).
#ifndef ROCC_DRIVER_H
#define ROCC_DRIVER_H

#include <stddef.h>
#include <stdint.h>

#define ROCC_OPCODE 0x0Bu

// Command ids (funct7 field).
#define ROCC_CMD_CFG     0x00u
#define ROCC_CMD_LD_W    0x01u
#define ROCC_CMD_LD_A    0x02u
#define ROCC_CMD_EXEC    0x03u
#define ROCC_CMD_READ    0x04u
#define ROCC_CMD_BIAS_WR 0x05u
#define ROCC_CMD_PERF_RD 0x06u

// funct3 = {xd, xs1, xs2}
#define ROCC_F3_A2 0x3u  // xd=0, xs1=1, xs2=1
#define ROCC_F3_R1 0x6u  // xd=1, xs1=1, xs2=0

// Config register indices (CFG).
#define ROCC_CFG_INPUT_BASE  0u
#define ROCC_CFG_WEIGHT_BASE 1u
#define ROCC_CFG_OUTPUT_BASE 2u
#define ROCC_CFG_K           3u
#define ROCC_CFG_N           4u
#define ROCC_CFG_SHIFT       5u
#define ROCC_CFG_SHIFT_ALT   6u
#define ROCC_CFG_TILE_K      7u
#define ROCC_CFG_SCRATCH_W   8u
#define ROCC_CFG_SCRATCH_A   9u
#define ROCC_CFG_SCRATCH_O   10u
#define ROCC_CFG_CLEAR_ERROR 15u

// Hardware performance counter selectors (PERF_RD).
// 0-6: aggregate counters; 7-20: per-FSM-state cycle counters (busy states).
#define ROCC_PERF_BUSY       0u
#define ROCC_PERF_DMA        1u
#define ROCC_PERF_MAC        2u
#define ROCC_PERF_STALL      3u
#define ROCC_PERF_COMMANDS   4u
#define ROCC_PERF_DMA_WORDS  5u
#define ROCC_PERF_ERROR      6u
#define ROCC_PERF_STATE_IDLE 7u
#define ROCC_PERF_STATE_RESP 8u
#define ROCC_PERF_STATE_LD_RUN 9u
#define ROCC_PERF_STATE_LD_WAIT 10u
#define ROCC_PERF_STATE_EX_CLEAR 11u
#define ROCC_PERF_STATE_EX_RD_IN 12u
#define ROCC_PERF_STATE_EX_CAP_IN 13u
#define ROCC_PERF_STATE_EX_RD_W 14u
#define ROCC_PERF_STATE_EX_CAP_W 15u
#define ROCC_PERF_STATE_EX_MAC_LOAD 16u
#define ROCC_PERF_STATE_EX_MAC_RUN 17u
#define ROCC_PERF_STATE_EX_NEXT 18u
#define ROCC_PERF_STATE_EX_PP 19u
#define ROCC_PERF_STATE_EX_WRITE 20u
#define ROCC_PERF_STATE_COUNT 21u
#define ROCC_PERF_ERROR      6u

// Must match rtl/top_accelerator.sv SPAD_DEPTH.
#ifndef ROCC_SPAD_DEPTH
#define ROCC_SPAD_DEPTH 4096u
#endif

// READ select encoding: bit4 selects raw int32 accumulator+bias, bits3:0 col.
#define ROCC_READ_COL(n)     ((uint32_t)(n) & 0xFu)
#define ROCC_READ_RAW(n)     (0x10u | ((uint32_t)(n) & 0xFu))

// Returns nonzero if `p`/`bytes` can be encoded as a 32-bit word-aligned DMA
// address range without overflow or pointer truncation.
static inline int rocc_dma_ptr_ok(const void *p, size_t bytes) {
    uintptr_t a = (uintptr_t)p;
    uint64_t end;
    if ((a & (uintptr_t)3u) != 0u) {
        return 0;
    }
    if (a > (uintptr_t)UINT32_MAX) {
        return 0;
    }
    if ((uintptr_t)(uint32_t)a != a) {
        return 0;
    }
    end = (uint64_t)a + (uint64_t)bytes;
    if (end > 0x100000000ULL) {
        return 0;
    }
    return 1;
}

static inline int rocc_dma_range_ok(uint32_t mem_addr, size_t bytes) {
    uint64_t end = (uint64_t)mem_addr + (uint64_t)bytes;
    if ((mem_addr & 3u) != 0u) {
        return 0;
    }
    return end <= 0x100000000ULL;
}

// Raw instruction wrappers. The asm is volatile and clobbers memory so the
// compiler cannot reorder ordinary memory accesses across a DMA command.
static inline void rocc_cfg(uint32_t idx, uint32_t val) {
    __asm__ volatile(".insn r 0x0B, 3, 0, x0, %0, %1"
                     :
                     : "r"(idx), "r"(val)
                     : "memory");
}

static inline void rocc_bias_wr(uint32_t col, int32_t bias) {
    __asm__ volatile(".insn r 0x0B, 3, 5, x0, %0, %1"
                     :
                     : "r"(col), "r"((uint32_t)bias)
                     : "memory");
}

static inline void rocc_exec_raw(uint32_t in_spad, uint32_t w_spad,
                                 uint32_t out_spad) {
    uint32_t rs2 = ((w_spad & 0xFFFFu) << 16) | (out_spad & 0xFFFFu);
    __asm__ volatile(".insn r 0x0B, 3, 3, x0, %0, %1"
                     :
                     : "r"(in_spad), "r"(rs2)
                     : "memory");
}

static inline uint32_t rocc_read_raw_col(uint32_t sel) {
    uint32_t v;
    __asm__ volatile(".insn r 0x0B, 6, 4, %0, %1, x0"
                     : "=r"(v)
                     : "r"(sel)
                     : "memory");
    return v;
}

static inline uint32_t rocc_perf_rd(uint32_t sel) {
    uint32_t v;
    __asm__ volatile(".insn r 0x0B, 6, 6, %0, %1, x0"
                     : "=r"(v)
                     : "r"(sel)
                     : "memory");
    return v;
}

static inline int rocc_ld_raw(uint32_t cmd, uint32_t mem_addr,
                              uint32_t spad_dst, uint32_t nwords) {
    uint32_t rs2;
    if (!rocc_dma_range_ok(mem_addr, (size_t)nwords * 4u)) {
        return -1;
    }
    if (nwords == 0u) {
        // Defined safe no-op; still issue so hardware retires the command.
        rs2 = ((uint32_t)(spad_dst & 0xFFFFu));
        __asm__ volatile(".insn r 0x0B, 3, 1, x0, %0, %1"
                         :
                         : "r"(mem_addr), "r"(rs2)
                         : "memory");
        return 0;
    }
    if (nwords > 0xFFFFu || spad_dst >= ROCC_SPAD_DEPTH ||
        nwords > ROCC_SPAD_DEPTH || spad_dst + nwords > ROCC_SPAD_DEPTH) {
        return -1;
    }
    rs2 = (nwords << 16) | (spad_dst & 0xFFFFu);
    if (cmd == ROCC_CMD_LD_W) {
        __asm__ volatile(".insn r 0x0B, 3, 1, x0, %0, %1"
                         :
                         : "r"(mem_addr), "r"(rs2)
                         : "memory");
    } else {
        __asm__ volatile(".insn r 0x0B, 3, 2, x0, %0, %1"
                         :
                         : "r"(mem_addr), "r"(rs2)
                         : "memory");
    }
    return 0;
}

static inline int rocc_ld_w(const void *src, uint32_t spad_dst,
                            uint32_t nwords) {
    if (!rocc_dma_ptr_ok(src, (size_t)nwords * 4u)) {
        return -1;
    }
    return rocc_ld_raw(ROCC_CMD_LD_W, (uint32_t)(uintptr_t)src, spad_dst,
                       nwords);
}

static inline int rocc_ld_a(const void *src, uint32_t spad_dst,
                            uint32_t nwords) {
    if (!rocc_dma_ptr_ok(src, (size_t)nwords * 4u)) {
        return -1;
    }
    return rocc_ld_raw(ROCC_CMD_LD_A, (uint32_t)(uintptr_t)src, spad_dst,
                       nwords);
}

static inline int rocc_exec(uint32_t in_spad, uint32_t w_spad,
                            uint32_t out_spad) {
    if (in_spad >= ROCC_SPAD_DEPTH || w_spad >= ROCC_SPAD_DEPTH ||
        out_spad >= ROCC_SPAD_DEPTH) {
        return -1;
    }
    rocc_exec_raw(in_spad, w_spad, out_spad);
    return 0;
}

// Signed INT8 output column read (response is sign-extended by the host core).
static inline int32_t rocc_read_i8(uint32_t col) {
    return (int32_t)rocc_read_raw_col(ROCC_READ_COL(col));
}

// Raw pre-shift accumulator+bias logit (INT32).
static inline int32_t rocc_read_logit(uint32_t col) {
    return (int32_t)rocc_read_raw_col(ROCC_READ_RAW(col));
}

// Reads the 64-bit mcycle CSR as two 32-bit halves (RV32 Zicsr).
static inline uint64_t rocc_rd_mcycle(void) {
    uint32_t lo, hi, hi2;
    __asm__ volatile("csrr %0, mcycle" : "=r"(lo) : : "memory");
    __asm__ volatile("csrr %0, mcycleh" : "=r"(hi) : : "memory");
    __asm__ volatile("csrr %0, mcycle" : "=r"(hi2) : : "memory");
    (void)hi2;
    return ((uint64_t)hi << 32) | lo;
}

#endif // ROCC_DRIVER_H
