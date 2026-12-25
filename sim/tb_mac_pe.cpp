// tb_mac_pe.cpp — Verilator C++ testbench for mac_pe.
// Drives directed corner cases + constrained-random vectors (logged seed)
// and compares against a C++ integer reference model with exact equality.
// Compares the REGISTERED acc value after the posedge commit.
#include "Vmac_pe.h"
#include <cstdio>
#include <cstdint>
#include <climits>
#include <utility>

int main(int argc, char** argv) {
    uint32_t seed = 314159u;
    if (argc > 1) seed = (uint32_t)atoi(argv[1]);

    Vmac_pe* dut = new Vmac_pe;

    auto reset_dut = [&]() {
        dut->clk = 0; dut->reset = 1; dut->en = 0; dut->clear_acc = 0;
        dut->a = 0; dut->b = 0;
        dut->eval();          // comb
        dut->clk = 1; dut->eval();  // posedge: reset captures
        dut->clk = 0; dut->reset = 0; dut->eval();  // negedge: deassert
    };

    // Reference model (int64 accumulator to model clamping correctly)
    int64_t ref_acc = 0;
    auto ref_next = [&](int8_t av, int8_t bv, int en_v, int clr_v) {
        int64_t wide = ref_acc + ((int64_t)av * (int64_t)bv);
        int32_t n; int o;
        if (clr_v) { n = 0; o = 0; ref_acc = 0; }
        else if (en_v) {
            if (wide < INT32_MIN) { n = INT32_MIN; o = 1; ref_acc = INT32_MIN; }
            else if (wide > INT32_MAX) { n = INT32_MAX; o = 1; ref_acc = INT32_MAX; }
            else { n = (int32_t)wide; o = 0; ref_acc = wide; }
        } else { n = (int32_t)ref_acc; o = 0; }
        return std::make_pair(n, o);
    };

    int64_t tests = 0, errors = 0;
    auto check = [&](int8_t av, int8_t bv, int en_v, int clr_v,
                     int32_t exp_acc, int exp_ovf) {
        tests++;
        dut->a = av; dut->b = bv; dut->en = en_v; dut->clear_acc = clr_v;
        dut->clk = 0; dut->eval();   // negedge: comb computes acc_next/ovf for this cycle
        int dut_ovf = dut->ovf ? 1 : 0;       // ovf for THIS cycle (capture before posedge)
        dut->clk = 1; dut->eval();   // posedge: acc <= acc_next
        int32_t dut_acc = (int32_t)dut->acc;  // committed new acc
        dut->clk = 0; dut->eval();   // negedge: settle for next cycle
        if (dut_acc != exp_acc) {
            errors++;
            printf("MISMATCH acc: a=%d b=%d en=%d clr=%d dut=%d exp=%d\n",
                   (int)av,(int)bv,en_v,clr_v,dut_acc,exp_acc);
        }
        if (dut_ovf != exp_ovf) {
            errors++;
            printf("MISMATCH ovf: a=%d b=%d en=%d clr=%d dut=%d exp=%d\n",
                   (int)av,(int)bv,en_v,clr_v,dut_ovf,exp_ovf);
        }
    };

    auto apply_check = [&](int8_t av, int8_t bv, int en_v, int clr_v) {
        auto pr = ref_next(av, bv, en_v, clr_v);
        check(av, bv, en_v, clr_v, pr.first, pr.second);
    };

    reset_dut();

    // Directed corner cases
    apply_check(127,127,1,0); apply_check(127,127,1,0); apply_check(127,127,1,0);
    apply_check(-128,-128,1,0);
    apply_check(127,-128,1,0);
    apply_check(-128,127,1,0);
    apply_check(0,0,1,0);
    apply_check(127,127,1,0); apply_check(0,0,0,1); apply_check(0,0,0,0);
    apply_check(5,5,1,0); apply_check(0,0,0,0); apply_check(0,0,0,0);

    // overflow saturation
    for (int i = 0; i < 200000; i++) apply_check(127,127,1,0);

    // Constrained random (logged seed)
    srand(seed);
    for (int i = 0; i < 10000; i++) {
        int8_t ra = (int8_t)(rand() % 256) - 128;
        int8_t rb = (int8_t)(rand() % 256) - 128;
        apply_check(ra, rb, rand() & 1, rand() & 1);
    }

    printf("tb_mac_pe: tests=%lld errors=%lld seed=%u\n",
           (long long)tests, (long long)errors, seed);
    if (errors == 0) printf("tb_mac_pe: ALL PASS\n");
    else printf("tb_mac_pe: FAIL\n");

    delete dut;
    return (errors == 0) ? 0 : 1;
}
