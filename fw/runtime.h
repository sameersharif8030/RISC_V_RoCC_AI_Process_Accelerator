// runtime.h — bare-metal firmware runtime contract for the rocc-clean SoC.
#ifndef FW_RUNTIME_H
#define FW_RUNTIME_H

#include <stdint.h>

// Fixed memory map (byte addresses in the 32 KiB system memory).
#define FW_INPUT_BASE   0x6000u
#define FW_OUTPUT_BASE  0x7000u
#define FW_MAGIC_ADDR   0x7FF0u
#define FW_MAGIC_VAL    0xD0E0BEEFu
#define FW_CYCLE_START  0x7FE4u
#define FW_CYCLE_END    0x7FE8u
#define FW_BATCH        4u
#define FW_IMG_BYTES    784u

// Firmware output record layout (relative to FW_OUTPUT_BASE).
#define FW_OUT_MAGIC        0x000u
#define FW_OUT_STATUS       0x004u
#define FW_OUT_MCYCLE_LO    0x008u
#define FW_OUT_MCYCLE_HI    0x00Cu
#define FW_OUT_PERF_BUSY    0x010u
#define FW_OUT_PERF_DMA     0x014u
#define FW_OUT_PERF_MAC     0x018u
#define FW_OUT_PERF_STALL   0x01Cu
#define FW_OUT_PERF_CMDS    0x020u
#define FW_OUT_PERF_WORDS   0x024u
#define FW_OUT_PERF_ERROR   0x028u
// Per-FSM-state cycle counters: ROCC_PERF_STATE_IDLE..ROCC_PERF_STATE_WRITE
// (21 x 4 bytes), immediately after the aggregate perf block.
#define FW_OUT_PERF_STATE0  0x02Cu
#define FW_OUT_PERF_STATE1  0x030u
#define FW_OUT_PERF_STATE2  0x034u
#define FW_OUT_PERF_STATE3  0x038u
#define FW_OUT_PERF_STATE4  0x03Cu
#define FW_OUT_PERF_STATE5  0x040u
#define FW_OUT_PERF_STATE6  0x044u
#define FW_OUT_PERF_STATE7  0x048u
#define FW_OUT_PERF_STATE8  0x04Cu
#define FW_OUT_PERF_STATE9  0x050u
#define FW_OUT_PERF_STATE10 0x054u
#define FW_OUT_PERF_STATE11 0x058u
#define FW_OUT_PERF_STATE12 0x05Cu
#define FW_OUT_PERF_STATE13 0x060u
#define FW_OUT_PERF_STATE14 0x064u
#define FW_OUT_PERF_STATE15 0x068u
#define FW_OUT_PERF_STATE16 0x06Cu
#define FW_OUT_PERF_STATE17 0x070u
#define FW_OUT_PERF_STATE18 0x074u
#define FW_OUT_PERF_STATE19 0x078u
#define FW_OUT_PERF_STATE20 0x07Cu
#define FW_OUT_IMG_BASE     0x100u
#define FW_OUT_IMG_STRIDE   0x100u
#define FW_OUT_LOGITS       0x000u  // 10 x int32
#define FW_OUT_PRED         0x028u  // int32
#define FW_OUT_OUTS         0x02Cu  // 10 x int8 packed in 3 words
#define FW_OUT_HIDDEN       0x03Cu  // 16 x int8 packed in 4 words

static inline void fw_wr32(uint32_t addr, uint32_t val) {
    *(volatile uint32_t *)(uintptr_t)addr = val;
}

static inline uint32_t fw_rd32(uint32_t addr) {
    return *(volatile uint32_t *)(uintptr_t)addr;
}

void fw_exit(uint32_t status);

#endif // FW_RUNTIME_H
