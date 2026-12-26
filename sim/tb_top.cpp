// tb_top.cpp — Integrated system test (Phase 6).
//
// Minimal RISC-V program in imem:
//   ADDI x1,x0,42   ; ADDI x2,x0,0   ; SW x1,0(x2) -> mem[0]=42   ; BEQ x0,x0,0 halt
//
// top.sv owns the unified memory (dmem). Testbench drives imem only and reads
// back top.sv's mem[0] for verification.
#include "Vtop.h"
#include <cstdio>
#include <cstdint>

static Vtop* dut;

static void tick(int cyc=1){for(int i=0;i<cyc;i++){dut->clk=0;dut->eval();dut->clk=1;dut->eval();}}
static void reset_dut(){dut->clk=0;dut->reset=1;dut->eval();dut->clk=1;dut->eval();dut->clk=0;dut->reset=0;dut->eval();}

int main(){
    dut=new Vtop;reset_dut();
    static const uint32_t prog[]={0x02a00093,0x00000113,0x00112023,0x00000063}; // ADDI x1,x0,42; ADDI x2,x0,0; SW x1,0(x2); BEQ x0,x0,0 halt
    static uint32_t imem[4096];
    for(size_t i=0;i<sizeof(prog)/sizeof(prog[0]);i++)imem[i]=prog[i];
    int errors=0;
    for(int cycle=0;cycle<60;cycle++){
        dut->imem_rdata=imem[dut->imem_addr/4];
        tick(1);
    }
    uint32_t m0 = dut->top_mem0;
    printf("final pc=0x%x mem[0]=%u (expect 42)\n",(unsigned)dut->top_pc,m0);
    if(m0!=42){printf("FAIL\n");errors++;}
    else printf("PASS\n");
    delete dut;return errors?1:0;
}
