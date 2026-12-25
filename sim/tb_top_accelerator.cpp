// tb_top_accelerator.cpp — Verilator C++ testbench for top_accelerator.
//
// Directed functional test: configure (CFG), write bias (BIAS_WR), run one
// MAC tile (EXEC), read output (READ). Compares the post-process result
// against a C++ integer reference model with exact equality.
//
// Handshake model:
//   cmd side:  present cmd_* at negedge; accel asserts cmd_ready when IDLE.
//             We wait until cmd_ready==1, then raise cmd_valid at posedge,
//             hold one cycle, lower cmd_valid.
//   resp side: accel asserts resp_valid; we accept when resp_ready==1.
//
// MEM port is not exercised in this step (DMA comes in Phase 3b); LD_W/LD_A
// are therefore not tested here. Only CFG, BIAS_WR, EXEC, READ.
#include "Vtop_accelerator.h"
#include <cstdio>
#include <cstdint>
#include <climits>

static int ARRAY_N = 4;

int main(int argc, char** argv) {
    uint32_t seed = 424242u;
    if (argc > 1) seed = (uint32_t)atoi(argv[1]);

    Vtop_accelerator* dut = new Vtop_accelerator;

    auto tick = [&](int cyc=1) {
        for (int i = 0; i < cyc; i++) {
            dut->clk = 0; dut->eval();
            dut->clk = 1; dut->eval();
        }
    };

    auto reset_dut = [&]() {
        dut->clk = 0; dut->reset = 1;
        dut->cmd_valid = 0; dut->cmd_opcode = 0; dut->cmd_funct7 = 0;
        dut->cmd_funct3 = 0; dut->cmd_rs1 = 0; dut->cmd_rs2 = 0; dut->cmd_rd = 0;
        dut->resp_ready = 0;
        dut->mem_req_ready = 0; dut->mem_resp_valid = 0; dut->mem_resp_rdata = 0;
        dut->eval();
        dut->clk = 1; dut->eval();
        dut->clk = 0; dut->reset = 0; dut->eval();
    };

    // Capture the response pulse (asserted 1 cycle after a response-producing
    // command is accepted). Cleared at the start of each command.
    static uint32_t last_resp_data = 0;

    // Issue one command and wait until accepted (cmd_ready high).
    auto issue_cmd = [&](uint8_t opcode, uint8_t funct7, uint8_t funct3,
                         uint32_t rs1, uint32_t rs2, uint8_t rd) {
        last_resp_data = 0;
        // wait until IDLE (cmd_ready will be 1)
        for (int w = 0; w < 1000; w++) {
            dut->cmd_valid = 0;
            dut->cmd_opcode = opcode; dut->cmd_funct7 = funct7;
            dut->cmd_funct3 = funct3; dut->cmd_rs1 = rs1; dut->cmd_rs2 = rs2;
            dut->cmd_rd = rd;
            dut->clk = 0; dut->eval();
            if (dut->cmd_ready) break;
            dut->clk = 1; dut->eval();
        }
        // present valid at posedge, hold one cycle (cmd accepted here)
        dut->cmd_valid = 1;
        dut->clk = 1; dut->eval();
        dut->clk = 0; dut->eval();
        dut->cmd_valid = 0;
        // wait for the resp_valid pulse and capture resp_data
        for (int w = 0; w < 200; w++) {
            dut->resp_ready = 1;
            dut->clk = 0; dut->eval();
            if (dut->resp_valid) {
                last_resp_data = dut->resp_data;
                dut->clk = 1; dut->eval();
                dut->clk = 0; dut->eval();
                dut->resp_ready = 0;
                return;
            }
            dut->clk = 1; dut->eval();
        }
    };

    // Wait for a response, then capture it (assume resp_ready=1).
    auto wait_resp = [&](uint32_t &out_data) {
        for (int w = 0; w < 10000; w++) {
            dut->resp_ready = 1;
            dut->clk = 0; dut->eval();
            if (dut->resp_valid) {
                out_data = dut->resp_data;
                dut->clk = 1; dut->eval();
                dut->clk = 0; dut->eval();
                dut->resp_ready = 0;
                return;
            }
            dut->clk = 1; dut->eval();
        }
        printf("ERROR: no resp_valid within timeout\n");
    };

    reset_dut();
    tick(2);

    int errors = 0;
    int tests = 0;

    // ---------- CFG: set K=4, N=4, shift1=2 ----------
    // cfg index 3 = K, index 4 = N, index 5 = shift1
    issue_cmd(0x0B, 0x00, 0b011, 3, 4, 0);   // CFG K=4
    issue_cmd(0x0B, 0x00, 0b011, 4, 4, 0);   // CFG N=4
    issue_cmd(0x0B, 0x00, 0b011, 5, 2, 0);   // CFG shift1=2

    // ---------- BIAS_WR: bias[col]=10 for all columns ----------
    for (int c = 0; c < ARRAY_N; c++)
        issue_cmd(0x0B, 0x05, 0b011, c, 10, 0);  // rs1=col, rs2=bias=10

    // ---------- EXEC: one MAC tile ----------
    // input addr=0 (rs1), weight addr=1, out addr=2 (packed in rs2)
    // rs2 = {w_addr<<16 | out_addr}
    uint32_t rs2 = (1u<<16) | 2u;
    issue_cmd(0x0B, 0x03, 0b011, 0, rs2, 0);   // EXEC

    // ---------- READ: read output column 0 ----------
    // READ: rs1 = src select (0=output buffer col0), rd = dest
    issue_cmd(0x0B, 0x04, 0b110, 0, 0, 10);   // xd=1,xs1=1,xs2=0 ; rd=10
    uint32_t resp_data = last_resp_data;

    // C++ reference: with scratchpad all zeros, MAC acc=0 -> post-process:
    // (0 + bias)>>shift then ReLU/sat. bias=10, shift=2: 10>>2 = 2.
    int8_t exp_out = 2;
    int8_t got = (int8_t)resp_data;
    tests++;
    if (got != exp_out) { errors++; printf("MISMATCH READ: dut=%d exp=%d\n", (int)got, (int)exp_out); }

    printf("tb_top_accelerator: tests=%d errors=%d seed=%u\n", tests, errors, seed);
    if (errors == 0) printf("tb_top_accelerator: ALL PASS\n");
    else printf("tb_top_accelerator: FAIL\n");

    delete dut;
    return (errors == 0) ? 0 : 1;
}
