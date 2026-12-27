// mlp_scalar.c — scalar RV32IM baseline with identical integer arithmetic.
//
// -O2, word loads (4 INT8 per load), 4-MAC inner tiling. Same weights, biases,
// shifts, floor arithmetic right shift, ReLU, clamp and logits as the
// accelerated path so predictions/logits are bit-identical by construction.
#include <stdint.h>

#include "model_params.h"
#include "rocc_driver.h"
#include "runtime.h"

static uint32_t hidden_words[FW_BATCH][4] __attribute__((aligned(4)));

// Unaligned-safe 32-bit little-endian load (compiles to LW when aligned).
static inline uint32_t ld32(const void *p) {
    uint32_t v;
    __builtin_memcpy(&v, p, 4);
    return v;
}

static inline int32_t sx8(uint32_t v) {
    return (int32_t)(int8_t)(v & 0xFFu);
}

static inline int32_t asr32(int32_t v, uint32_t s) {
    return v >> s;  // GCC on RISC-V emits arithmetic shift (floor toward -inf)
}

// K must be a multiple of 4; x and w are byte arrays of K signed INT8 values.
static inline int32_t dot_i8(const uint8_t *x, const uint8_t *w, uint32_t k) {
    int32_t acc = 0;
    for (uint32_t j = 0; j < k; j += 4u) {
        uint32_t xw = ld32(x + j);
        uint32_t ww = ld32(w + j);
        acc += sx8(xw) * sx8(ww);
        acc += sx8(xw >> 8) * sx8(ww >> 8);
        acc += sx8(xw >> 16) * sx8(ww >> 16);
        acc += sx8(xw >> 24) * sx8(ww >> 24);
    }
    return acc;
}

static inline int32_t pp_int8(int32_t raw, uint32_t shift) {
    int32_t v = asr32(raw, shift);
    if (v < 0) {
        v = 0;
    }
    if (v > 127) {
        v = 127;
    }
    return v;
}

static inline void out_wr(uint32_t byte_off, uint32_t val) {
    fw_wr32(FW_OUTPUT_BASE + byte_off, val);
}

int main(void) {
    uint64_t t0 = rocc_rd_mcycle();
    const uint8_t *input = (const uint8_t *)(uintptr_t)FW_INPUT_BASE;

    // Layer 1
    for (uint32_t i = 0; i < FW_BATCH; i++) {
        const uint8_t *x = input + i * FW_IMG_BYTES;
        hidden_words[i][0] = 0u;
        hidden_words[i][1] = 0u;
        hidden_words[i][2] = 0u;
        hidden_words[i][3] = 0u;
        for (uint32_t n = 0; n < 16u; n++) {
            int32_t raw = dot_i8(x, (const uint8_t *)&layer1_w[n * 784u], 784u) +
                          layer1_b[n];
            int32_t h = pp_int8(raw, LAYER1_SHIFT);
            hidden_words[i][n >> 2] |=
                ((uint32_t)(uint8_t)h) << ((n & 3u) * 8u);
        }
    }

    // Layer 2
    for (uint32_t i = 0; i < FW_BATCH; i++) {
        const uint8_t *x = (const uint8_t *)&hidden_words[i][0];
        int32_t logits[10];
        int32_t outs[10];
        int32_t pred = 0;
        int32_t best = -1;
        for (uint32_t n = 0; n < 10u; n++) {
            int32_t raw = dot_i8(x, (const uint8_t *)&layer2_w[n * 16u], 16u) +
                          layer2_b[n];
            logits[n] = raw;
            outs[n] = pp_int8(raw, LAYER2_SHIFT);
            if (outs[n] > best) {
                best = outs[n];
                pred = (int32_t)n;
            }
        }
        uint32_t base = FW_OUT_IMG_BASE + i * FW_OUT_IMG_STRIDE;
        for (uint32_t n = 0; n < 10u; n++) {
            out_wr(base + FW_OUT_LOGITS + n * 4u, (uint32_t)logits[n]);
        }
        out_wr(base + FW_OUT_PRED, (uint32_t)pred);
        uint32_t w0 = (uint32_t)(uint8_t)outs[0] |
                      ((uint32_t)(uint8_t)outs[1] << 8) |
                      ((uint32_t)(uint8_t)outs[2] << 16) |
                      ((uint32_t)(uint8_t)outs[3] << 24);
        uint32_t w1 = (uint32_t)(uint8_t)outs[4] |
                      ((uint32_t)(uint8_t)outs[5] << 8) |
                      ((uint32_t)(uint8_t)outs[6] << 16) |
                      ((uint32_t)(uint8_t)outs[7] << 24);
        uint32_t w2 = (uint32_t)(uint8_t)outs[8] |
                      ((uint32_t)(uint8_t)outs[9] << 8);
        out_wr(base + FW_OUT_OUTS + 0u, w0);
        out_wr(base + FW_OUT_OUTS + 4u, w1);
        out_wr(base + FW_OUT_OUTS + 8u, w2);
        for (uint32_t k = 0; k < 4u; k++) {
            out_wr(base + FW_OUT_HIDDEN + k * 4u, hidden_words[i][k]);
        }
    }
    uint64_t t1 = rocc_rd_mcycle();
    uint64_t delta = t1 - t0;
    out_wr(FW_OUT_MCYCLE_LO, (uint32_t)(delta & 0xFFFFFFFFu));
    out_wr(FW_OUT_MCYCLE_HI, (uint32_t)(delta >> 32));
    out_wr(FW_OUT_PERF_BUSY, 0u);
    out_wr(FW_OUT_PERF_DMA, 0u);
    out_wr(FW_OUT_PERF_MAC, 0u);
    out_wr(FW_OUT_PERF_STALL, 0u);
    out_wr(FW_OUT_PERF_CMDS, 0u);
    out_wr(FW_OUT_PERF_WORDS, 0u);
    out_wr(FW_OUT_PERF_ERROR, 0u);
    fw_exit(0u);
    return 0;
}
