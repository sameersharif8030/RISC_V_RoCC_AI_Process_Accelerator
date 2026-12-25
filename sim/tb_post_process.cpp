// tb_post_process.cpp — Verilator C++ testbench for post_process.
// Fused per-output post-process: bias add -> arithmetic shift -> ReLU -> INT8 saturate.
// Compares DUT against a C++ integer reference model with exact equality.
// Directed corners + constrained-random vectors (logged seed).
#include "Vpost_process.h"
#include <cstdio>
#include <cstdint>
#include <climits>

int main(int argc, char** argv) {
    uint32_t seed = 246801u;
    if (argc > 1) seed = (uint32_t)atoi(argv[1]);

    Vpost_process* dut = new Vpost_process;

    auto reset_dut = [&]() {
        dut->clk = 0; dut->reset = 1; dut->en = 0;
        dut->acc = 0; dut->bias = 0; dut->shift = 0;
        dut->eval();
        dut->clk = 1; dut->eval();
        dut->clk = 0; dut->reset = 0; dut->eval();
    };

    int64_t tests = 0, errors = 0;
    auto check = [&](int32_t av, int32_t bv, int sh, int en_v,
                     int8_t exp_out, int exp_sat) {
        tests++;
        dut->acc = av; dut->bias = bv; dut->shift = sh; dut->en = en_v;
        dut->clk = 0; dut->eval();   // negedge: comb
        dut->clk = 1; dut->eval();   // posedge: out <= result
        dut->clk = 0; dut->eval();   // negedge: committed
        int8_t got_out = (int8_t)dut->out;
        int got_sat = dut->sat ? 1 : 0;
        if (got_out != exp_out) {
            errors++;
            printf("MISMATCH out: acc=%d bias=%d shift=%d dut=%d exp=%d\n",
                   av, bv, sh, (int)got_out, (int)exp_out);
        }
        if (got_sat != exp_sat) {
            errors++;
            printf("MISMATCH sat: acc=%d bias=%d shift=%d dut=%d exp=%d\n",
                   av, bv, sh, got_sat, exp_sat);
        }
    };

    reset_dut();

    // Reference model (matches RTL combinational logic; tracks held output)
    int8_t held_out = 0;
    int held_sat = 0;
    auto ref = [&](int32_t acc, int32_t bias, int shift, int en_v) {
        if (!en_v) return std::make_pair(held_out, held_sat);
        int64_t wide = (int64_t)acc + (int64_t)bias;
        int32_t add32;
        if (wide < INT32_MIN) add32 = INT32_MIN;
        else if (wide > INT32_MAX) add32 = INT32_MAX;
        else add32 = (int32_t)wide;
        int32_t shifted = add32 >> shift;   // C++ >> on signed = arithmetic (floor toward -inf) on GCC
        int32_t relu = (shifted < 0) ? 0 : shifted;
        int8_t out; int sat;
        if (relu > 127) { out = 127; sat = 1; }
        else { out = (int8_t)relu; sat = 0; }
        held_out = out; held_sat = sat;
        return std::make_pair(out, sat);
    };

    auto apply_check = [&](int32_t av, int32_t bv, int sh, int en_v) {
        auto pr = ref(av, bv, sh, en_v);
        check(av, bv, sh, en_v, pr.first, pr.second);
    };

    // Directed corners
    apply_check(100, 10, 1, 1);   // (100+10)>>1 = 55
    apply_check(-200, 0, 2, 1);   // ReLU -> 0
    apply_check(500, 0, 0, 1);    // saturate -> 127
    apply_check(-500, 0, 0, 1);   // ReLU kills -> 0
    apply_check(10, -50, 0, 1);   // negative -> ReLU -> 0
    apply_check(127, 0, 0, 1);    // 127
    apply_check(-128, 0, 0, 1);   // ReLU -> 0
    apply_check(0, 0, 0, 1);      // 0
    apply_check(200, 0, 0, 1);    // saturate -> 127
    apply_check(INT32_MAX, 1, 0, 1);  // bias-add overflow clamp -> 127
    apply_check(INT32_MIN, -1, 0, 1); // bias-add underflow clamp -> ReLU -> 0

    // en=0 holds previous output
    apply_check(100, 10, 1, 1);  // out=55
    apply_check(0, 0, 0, 0);     // hold: out stays 55
    check(0, 0, 0, 0, 55, 0);

    // Constrained random (logged seed)
    srand(seed);
    for (int i = 0; i < 10000; i++) {
        // bias-biased toward extremes to exercise saturation
        int32_t av;
        if (rand() % 3 == 0) av = (rand() % 2) ? INT32_MAX : INT32_MIN;
        else av = (int32_t)((rand() % 200000) - 100000);
        int32_t bv = (int32_t)((rand() % 400) - 200);
        int sh = rand() % 8;
        apply_check(av, bv, sh, 1);
    }

    printf("tb_post_process: tests=%lld errors=%lld seed=%u\n",
           (long long)tests, (long long)errors, seed);
    if (errors == 0) printf("tb_post_process: ALL PASS\n");
    else printf("tb_post_process: FAIL\n");

    delete dut;
    return (errors == 0) ? 0 : 1;
}
