// cycle_proof.c — validates mcycle and 64-bit counter reads in simulation.
#include <stdint.h>

#include "rocc_driver.h"
#include "runtime.h"

#define NOP_COUNT 100

int main(void) {
    uint64_t c_before = rocc_rd_mcycle();
    uint64_t c0 = rocc_rd_mcycle();

    // Testbench observes these two magic stores and counts the cycles between.
    fw_wr32(FW_CYCLE_START, 0x1u);
    __asm__ volatile(".rept 100\n nop\n .endr" ::: "memory");
    fw_wr32(FW_CYCLE_END, 0x2u);

    uint64_t c1 = rocc_rd_mcycle();
    uint64_t delta = c1 - c0;
    uint32_t monotonic = (c1 >= c0 && c0 >= c_before) ? 1u : 0u;

    fw_wr32(FW_OUTPUT_BASE + 0x100u, (uint32_t)(c_before & 0xFFFFFFFFu));
    fw_wr32(FW_OUTPUT_BASE + 0x104u, (uint32_t)(c_before >> 32));
    fw_wr32(FW_OUTPUT_BASE + 0x108u, (uint32_t)(c0 & 0xFFFFFFFFu));
    fw_wr32(FW_OUTPUT_BASE + 0x10Cu, (uint32_t)(c0 >> 32));
    fw_wr32(FW_OUTPUT_BASE + 0x110u, (uint32_t)(c1 & 0xFFFFFFFFu));
    fw_wr32(FW_OUTPUT_BASE + 0x114u, (uint32_t)(c1 >> 32));
    fw_wr32(FW_OUTPUT_BASE + 0x118u, (uint32_t)(delta & 0xFFFFFFFFu));
    fw_wr32(FW_OUTPUT_BASE + 0x11Cu, (uint32_t)(delta >> 32));
    fw_wr32(FW_OUTPUT_BASE + 0x120u, monotonic);
    fw_wr32(FW_OUTPUT_BASE + 0x124u, (uint32_t)NOP_COUNT);

    uint32_t ok = (delta >= (uint64_t)NOP_COUNT && monotonic) ? 0u : 1u;
    fw_exit(ok);
    return 0;
}
