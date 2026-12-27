// core_harness.cpp — drives rv32im_core through its imem/dmem ports.
// The core owns no memory; this harness provides the system memory
// (unified: program is loaded at byte 0, loads/stores see the same bytes).
// Outputs (stdout):
//   W <cycle> <rd> <val_hex>   register writeback (rd != 0)
//   M <word_idx> <word_hex>    final memory word within used range
//   HALT <cycles> <halted>     halt summary
// On cycle timeout prints HALT <cycles> 0.
#include "Vrv32im_core.h"
#include <cstdio>
#include <cstdint>
#include <cstdlib>

static const uint32_t MEM_BYTES = 16384;
static Vrv32im_core* dut;
static uint8_t mem[MEM_BYTES];
static int written[4096];

static uint8_t rd_byte(uint32_t a) { return (a < MEM_BYTES) ? mem[a] : 0; }
static void wr_byte(uint32_t a, uint8_t v) { if (a < MEM_BYTES) mem[a] = v; }

static uint32_t load_bytes(uint32_t addr, int size) {
    int n = (size == 2) ? 4 : (size == 1 ? 2 : 1);
    uint32_t v = 0;
    for (int k = 0; k < n; k++) v |= (uint32_t)rd_byte(addr + k) << (8 * k);
    return v;  // core performs sign/zero-extension via pend_funct3
}

static void store_bytes(uint32_t addr, int size, uint32_t val) {
    int n = (size == 2) ? 4 : (size == 1 ? 2 : 1);
    for (int k = 0; k < n; k++) wr_byte(addr + k, (uint8_t)(val >> (8 * k)));
}

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: %s prog.hex [max_cycles] [trace]\n", argv[0]); return 2; }
    for (uint32_t i = 0; i < MEM_BYTES; i++) mem[i] = 0;
    FILE* f = fopen(argv[1], "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", argv[1]); return 2; }
    char line[128];
    int wi = 0;
    while (fgets(line, sizeof line, f) && wi < 4096) {
        char* p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\n' || *p == '\0' || *p == '#' || *p == '/') continue;
        unsigned v = (unsigned)strtoul(p, nullptr, 16);
        mem[wi * 4 + 0] = v & 0xFF;
        mem[wi * 4 + 1] = (v >> 8) & 0xFF;
        mem[wi * 4 + 2] = (v >> 16) & 0xFF;
        mem[wi * 4 + 3] = (v >> 24) & 0xFF;
        wi++;
    }
    fclose(f);
    int max_cycles = argc > 2 ? atoi(argv[2]) : 5000;
    int trace = argc > 3 ? atoi(argv[3]) : 0;

    dut = new Vrv32im_core;
    // reset
    dut->clk = 0;
    dut->reset = 1;
    dut->imem_ready = 1;
    dut->dmem_req_ready = 1;
    dut->dmem_resp_valid = 0;
    dut->dmem_resp_rdata = 0;
    dut->rocc_cmd_ready = 1;
    dut->rocc_resp_valid = 0;
    dut->rocc_resp_rd = 0;
    dut->rocc_resp_data = 0;
    dut->imem_rdata = 0;
    dut->eval();
    dut->clk = 1; dut->eval();
    dut->clk = 0; dut->reset = 0; dut->eval();

    // dmem model state (1-cycle response)
    int pending = 0;
    uint32_t p_addr = 0;
    int p_size = 0;

    int prev_pc = -1, stable = 0;
    int halted = 0;
    int cyc = 0;
    int prog_len = wi;
    int drain = -1;
    for (cyc = 0; cyc < max_cycles; cyc++) {
        // Drive response for previous cycle's load request (if any).
        if (pending) {
            dut->dmem_resp_valid = 1;
            dut->dmem_resp_rdata = load_bytes(p_addr, p_size);
            pending = 0;
        } else {
            dut->dmem_resp_valid = 0;
            dut->dmem_resp_rdata = 0;
        }
        dut->dmem_req_ready = 1;

        // Drive imem for current fetch address (pc is registered/stable here).
        uint32_t ia = (uint32_t)dut->imem_addr;
        dut->imem_rdata = (uint32_t)rd_byte(ia) | ((uint32_t)rd_byte(ia + 1) << 8)
                        | ((uint32_t)rd_byte(ia + 2) << 16)
                        | ((uint32_t)rd_byte(ia + 3) << 24);

        // Settle all combinational logic with the driven inputs.
        dut->eval();

        // capture writeback (combinational, reflects this cycle's EX/RSP)
        if (dut->top_mem_rd_we && dut->top_mem_rd_addr != 0) {
            printf("W %d %u %08x\n", cyc, (unsigned)dut->top_mem_rd_addr,
                   (unsigned)dut->top_mem_rd_val);
        }
        if (dut->top_ex_wb_we && dut->top_ex_wb_rd != 0) {
            printf("W %d %u %08x\n", cyc, (unsigned)dut->top_ex_wb_rd,
                   (unsigned)dut->top_ex_wb_val);
        }
        if (trace) {
            printf("T %d %08x %u %u %08x %u %u %08x | DREQ v=%u w=%u a=%08x wd=%08x sz=%u | DRES v=%u rd=%08x\n", cyc,
                   (unsigned)dut->pc, (unsigned)dut->top_ex_valid,
                   (unsigned)dut->top_ex_rd, (unsigned)dut->top_ex_alu_out,
                   (unsigned)dut->top_mem_rd_we, (unsigned)dut->top_mem_rd_addr,
                   (unsigned)dut->top_mem_rd_val,
                   (unsigned)dut->dmem_req_valid, (unsigned)dut->dmem_req_wen,
                   (unsigned)dut->dmem_req_addr, (unsigned)dut->dmem_req_wdata,
                   (unsigned)dut->dmem_req_size,
                   (unsigned)dut->dmem_resp_valid, (unsigned)dut->dmem_resp_rdata);
        }

        // capture dmem request (store happens immediately; load is pending)
        if (dut->dmem_req_valid && dut->dmem_req_ready) {
            p_addr = (uint32_t)dut->dmem_req_addr;
            p_size = (int)dut->dmem_req_size;
            if (dut->dmem_req_wen) {
                store_bytes(p_addr, p_size, (uint32_t)dut->dmem_req_wdata);
                if (p_addr / 4 < 4096) written[p_addr / 4] = 1;
            } else {
                pending = 1;
            }
        }

        // halt detection: fetch leaves program, then drain in-flight pipeline.
        // A branch may redirect back into the program while draining, so cancel.
        if ((uint32_t)(dut->imem_addr >> 2) < (uint32_t)prog_len) {
            drain = -1;
        } else if (drain < 0) {
            drain = 6;
        }
        if (drain >= 0 && drain == 0) { halted = 1; break; }
        if (drain > 0) drain--;

        // posedge
        dut->clk = 1; dut->eval();
        dut->clk = 0; dut->eval();

        // self-loop halt detection: pc unchanged two edges in a row
        int pc = (int)dut->pc;
        if (pc == prev_pc) { stable++; if (stable >= 2) { halted = 1; break; } }
        else { stable = 0; prev_pc = pc; }
    }

    // dump only words written by stores
    for (int i = 0; i < 4096; i++) {
        if (written[i]) {
            uint32_t w = (uint32_t)mem[i*4+0] | ((uint32_t)mem[i*4+1]<<8)
                       | ((uint32_t)mem[i*4+2]<<16) | ((uint32_t)mem[i*4+3]<<24);
            printf("M %d %08x\n", i, w);
        }
    }
    printf("HALT %d %d\n", cyc, halted);
    delete dut;
    return 0;
}
