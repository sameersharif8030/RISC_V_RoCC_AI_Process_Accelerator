// mlp_accel.c — accelerated 784->16->10 INT8 MLP firmware (batch of 4 images).
//
// Weights live in .rodata (packed INT8, row-major) and are loaded into the
// scratchpad once per boot (resident mode) or before every EXEC when compiled
// with -DRELOAD_WEIGHTS. Predictions, raw INT32 logits, hidden activations,
// cycles and hardware perf counters are written to FW_OUTPUT_BASE; the
// testbench checks them bit-exactly against the Python golden model.
#include <stdint.h>

#include "model_params.h"
#include "rocc_driver.h"
#include "runtime.h"

// Scratchpad layout (words, SPAD_DEPTH=4096).
#define SPAD_IN   0u     // 196 words (layer1) / 4 words (layer2)
#define SPAD_OUT  200u   // 4 words
#define SPAD_W1   256u   // 16 * 196 = 3136 words
#define SPAD_W2   3392u  // 10 * 4 = 40 words

#define W1_WORDS ((16u * 784u) / 4u)
#define W2_WORDS ((10u * 16u) / 4u)

static uint32_t hidden_words[FW_BATCH][4] __attribute__((aligned(4)));

static inline void out_wr(uint32_t byte_off, uint32_t val) {
    fw_wr32(FW_OUTPUT_BASE + byte_off, val);
}

static void write_image_result(uint32_t i, const int32_t *logits,
                               const int32_t *outs, int32_t pred,
                               const uint32_t *hidden4) {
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
        out_wr(base + FW_OUT_HIDDEN + k * 4u, hidden4[k]);
    }
}

int main(void) {
    uint64_t t0 = rocc_rd_mcycle();
    int status = 0;

    if (!rocc_dma_ptr_ok((const void *)(uintptr_t)FW_INPUT_BASE,
                         FW_BATCH * FW_IMG_BYTES)) {
        status = 1;
    }
    if (!rocc_dma_ptr_ok(layer1_w, sizeof(layer1_w)) ||
        !rocc_dma_ptr_ok(layer2_w, sizeof(layer2_w))) {
        status = 2;
    }

    // ---------------- Layer 1: 784 -> 16 ----------------
    rocc_cfg(ROCC_CFG_K, 784u);
    rocc_cfg(ROCC_CFG_N, 16u);
    rocc_cfg(ROCC_CFG_SHIFT, LAYER1_SHIFT);
#ifndef RELOAD_WEIGHTS
    if (rocc_ld_w(layer1_w, SPAD_W1, W1_WORDS) != 0) {
        status = 3;
    }
#endif
    for (uint32_t n = 0; n < 16u; n++) {
        rocc_bias_wr(n, layer1_b[n]);
    }
    for (uint32_t i = 0; i < FW_BATCH; i++) {
        hidden_words[i][0] = 0u;
        hidden_words[i][1] = 0u;
        hidden_words[i][2] = 0u;
        hidden_words[i][3] = 0u;
        if (rocc_ld_a((const void *)(uintptr_t)(FW_INPUT_BASE + i * FW_IMG_BYTES),
                      SPAD_IN, 784u / 4u) != 0) {
            status = 4;
        }
#ifdef RELOAD_WEIGHTS
        if (rocc_ld_w(layer1_w, SPAD_W1, W1_WORDS) != 0) {
            status = 5;
        }
#endif
        if (rocc_exec(SPAD_IN, SPAD_W1, SPAD_OUT) != 0) {
            status = 6;
        }
        for (uint32_t n = 0; n < 16u; n++) {
            int8_t h = (int8_t)rocc_read_i8(n);
            hidden_words[i][n >> 2] |=
                ((uint32_t)(uint8_t)h) << ((n & 3u) * 8u);
        }
    }

    // ---------------- Layer 2: 16 -> 10 ----------------
    rocc_cfg(ROCC_CFG_K, 16u);
    rocc_cfg(ROCC_CFG_N, 10u);
    rocc_cfg(ROCC_CFG_SHIFT, LAYER2_SHIFT);
#ifndef RELOAD_WEIGHTS
    if (rocc_ld_w(layer2_w, SPAD_W2, W2_WORDS) != 0) {
        status = 7;
    }
#endif
    for (uint32_t n = 0; n < 10u; n++) {
        rocc_bias_wr(n, layer2_b[n]);
    }
    for (uint32_t i = 0; i < FW_BATCH; i++) {
        if (rocc_ld_a(&hidden_words[i][0], SPAD_IN, 4u) != 0) {
            status = 8;
        }
#ifdef RELOAD_WEIGHTS
        if (rocc_ld_w(layer2_w, SPAD_W2, W2_WORDS) != 0) {
            status = 9;
        }
#endif
        if (rocc_exec(SPAD_IN, SPAD_W2, SPAD_OUT) != 0) {
            status = 10;
        }
        int32_t logits[10];
        int32_t outs[10];
        int32_t pred = 0;
        int32_t best = -1;
        for (uint32_t n = 0; n < 10u; n++) {
            logits[n] = rocc_read_logit(n);
            outs[n] = (int32_t)rocc_read_i8(n);
            if (outs[n] > best) {
                best = outs[n];
                pred = (int32_t)n;
            }
        }
        write_image_result(i, logits, outs, pred, hidden_words[i]);
    }

    // Snapshot hardware performance counters (excluding the snapshot reads
    // themselves is not possible; each PERF_RD is a retired command).
    uint32_t p_busy = rocc_perf_rd(ROCC_PERF_BUSY);
    uint32_t p_dma = rocc_perf_rd(ROCC_PERF_DMA);
    uint32_t p_mac = rocc_perf_rd(ROCC_PERF_MAC);
    uint32_t p_stall = rocc_perf_rd(ROCC_PERF_STALL);
    uint32_t p_cmds = rocc_perf_rd(ROCC_PERF_COMMANDS);
    uint32_t p_words = rocc_perf_rd(ROCC_PERF_DMA_WORDS);
    uint32_t p_error = rocc_perf_rd(ROCC_PERF_ERROR);
    uint32_t p_state[ROCC_PERF_STATE_COUNT];
    for (uint32_t s = 0; s < ROCC_PERF_STATE_COUNT; s++) {
        p_state[s] = rocc_perf_rd((uint32_t)s);
    }
    uint64_t t1 = rocc_rd_mcycle();
    uint64_t delta = t1 - t0;

    out_wr(FW_OUT_MCYCLE_LO, (uint32_t)(delta & 0xFFFFFFFFu));
    out_wr(FW_OUT_MCYCLE_HI, (uint32_t)(delta >> 32));
    out_wr(FW_OUT_PERF_BUSY, p_busy);
    out_wr(FW_OUT_PERF_DMA, p_dma);
    out_wr(FW_OUT_PERF_MAC, p_mac);
    out_wr(FW_OUT_PERF_STALL, p_stall);
    out_wr(FW_OUT_PERF_CMDS, p_cmds);
    out_wr(FW_OUT_PERF_WORDS, p_words);
    out_wr(FW_OUT_PERF_ERROR, p_error);
    for (uint32_t s = 0; s < ROCC_PERF_STATE_COUNT; s++) {
        out_wr(FW_OUT_PERF_STATE0 + s * 4u, p_state[s]);
    }
    fw_exit((uint32_t)status);
    return status;
}
