// runtime.c — minimal bare-metal helpers (no libc required).
#include "runtime.h"

void fw_exit(uint32_t status) {
    // Publish header first, then the exit magic observed by the testbench.
    fw_wr32(FW_OUTPUT_BASE + FW_OUT_MAGIC, FW_MAGIC_VAL);
    fw_wr32(FW_OUTPUT_BASE + FW_OUT_STATUS, status);
    fw_wr32(FW_MAGIC_ADDR, FW_MAGIC_VAL);
    // Park the core in a self-loop; the testbench stops at the magic store.
    for (;;) {
        __asm__ volatile("nop");
    }
}
