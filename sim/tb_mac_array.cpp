// tb_mac_array.cpp — Verilator C++ testbench for mac_array.
// Output-stationary ARRAY_N x ARRAY_N INT8 MAC array.
// Dataflow: weights are loaded once (w_load, stationary), then activations a[r]
// are presented row-by-row over MAC cycles; each column c accumulates
//   ref_out[c] = sum_r a[r] * W[r][c]
// Compares DUT against a C++ integer reference model with exact equality.
// Directed corners + constrained-random vectors (logged seed).
#include "Vmac_array.h"
#include <cstdio>
#include <cstdint>
#include <climits>

int main(int argc, char** argv) {
    uint32_t seed = 987654u;
    if (argc > 1) seed = (uint32_t)atoi(argv[1]);

    const int N = 4; // ARRAY_N

    Vmac_array* dut = new Vmac_array;

    auto reset_dut = [&]() {
        dut->clk = 0; dut->reset = 1; dut->en = 0; dut->clear_acc = 0;
        dut->w_load = 0;
        for (int r = 0; r < N; r++) { dut->a_in[r] = 0; for (int c = 0; c < N; c++) dut->w[r][c] = 0; }
        dut->eval();
        dut->clk = 1; dut->eval();
        dut->clk = 0; dut->reset = 0; dut->eval();
    };

    int64_t tests = 0, errors = 0;
    auto check = [&](int8_t a[N], int en_v, int clr_v,
                     int32_t exp[N], int exp_ovf) {
        tests++;
        for (int r = 0; r < N; r++) dut->a_in[r] = a[r];
        dut->en = en_v; dut->clear_acc = clr_v;
        dut->clk = 0; dut->eval();   // negedge: comb
        int dut_ovf = dut->ovf ? 1 : 0;
        dut->clk = 1; dut->eval();   // posedge: acc <= acc_next
        dut->clk = 0; dut->eval();   // negedge: committed
        for (int c = 0; c < N; c++) {
            int32_t got = (int32_t)dut->acc_out[c];
            if (got != exp[c]) {
                errors++;
                printf("MISMATCH acc_out[%d]: en=%d clr=%d dut=%d exp=%d\n",
                       c, en_v, clr_v, got, exp[c]);
            }
        }
        if (dut_ovf != exp_ovf) {
            errors++;
            printf("MISMATCH ovf: en=%d clr=%d dut=%d exp=%d\n", en_v, clr_v, dut_ovf, exp_ovf);
        }
    };

    int32_t ref_out[N] = {0,0,0,0};
    int ref_ovf = 0;
    auto ref_step = [&](int8_t a[N], int8_t W[N][N], int en_v, int clr_v) {
        if (clr_v) { for (int c=0;c<N;c++) ref_out[c]=0; ref_ovf=0; }
        else if (en_v) {
            for (int c = 0; c < N; c++) {
                int64_t s = 0;
                for (int r = 0; r < N; r++) s += (int64_t)a[r] * (int64_t)W[r][c];
                int64_t wide = (int64_t)ref_out[c] + s;
                if (wide < INT32_MIN) { ref_out[c] = INT32_MIN; ref_ovf = 1; }
                else if (wide > INT32_MAX) { ref_out[c] = INT32_MAX; ref_ovf = 1; }
                else ref_out[c] = (int32_t)wide;
            }
        }
    };

    // ---- Load a fixed stationary weight matrix once ----
    int8_t W[N][N] = {{ 1,-2, 3,-4},
                      {-4, 3,-2, 1},
                      { 5, 6, 7, 8},
                      { 8, 7, 6, 5}};
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            dut->w[r][c] = W[r][c];
    dut->w_load = 1; dut->en = 0; dut->clear_acc = 0;
    for (int r = 0; r < N; r++) dut->a_in[r] = 0;
    dut->clk = 0; dut->eval();
    dut->clk = 1; dut->eval();  // capture weights into w_reg
    dut->clk = 0; dut->eval();
    dut->w_load = 0;

    // ---- Directed: all-max activation ----
    {
        int8_t a[N] = {127,127,127,127};
        ref_step(a, W, 1, 0);
        check(a, 1, 0, ref_out, ref_ovf);
        ref_step(a, W, 1, 0);
        check(a, 1, 0, ref_out, ref_ovf);
    }

    // clear_acc mid-stream
    {
        int8_t a[N] = {127,127,127,127};
        ref_step(a, W, 1, 0);
        check(a, 1, 0, ref_out, ref_ovf);
        ref_step(a, W, 0, 1); // clear
        check(a, 0, 1, ref_out, ref_ovf);
        ref_step(a, W, 1, 0); // restart
        check(a, 1, 0, ref_out, ref_ovf);
    }

    // mixed signs
    {
        int8_t a[N] = {127,-128,100,-50};
        ref_step(a, W, 1, 0);
        check(a, 1, 0, ref_out, ref_ovf);
    }

    // zero activation
    {
        int8_t a[N] = {0,0,0,0};
        ref_step(a, W, 1, 0);
        check(a, 1, 0, ref_out, ref_ovf);
    }

    // en=0 holds
    {
        int8_t a[N] = {5,5,5,5};
        ref_step(a, W, 1, 0);
        check(a, 1, 0, ref_out, ref_ovf);
        ref_step(a, W, 0, 0); // hold
        check(a, 0, 0, ref_out, ref_ovf);
        ref_step(a, W, 1, 0); // resume
        check(a, 1, 0, ref_out, ref_ovf);
    }

    // overflow saturation (repeated all-max)
    {
        int8_t a[N] = {127,127,127,127};
        for (int i = 0; i < 200000; i++) {
            ref_step(a, W, 1, 0);
            check(a, 1, 0, ref_out, ref_ovf);
        }
    }

    // ---- Constrained random (logged seed) ----
    // Reload random weights once, then random activations.
    srand(seed);
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++) {
            W[r][c] = (int8_t)(rand() % 256) - 128;
            dut->w[r][c] = W[r][c];
        }
    dut->w_load = 1;
    dut->clk = 0; dut->eval();
    dut->clk = 1; dut->eval();
    dut->clk = 0; dut->eval();
    dut->w_load = 0;

    for (int i = 0; i < 10000; i++) {
        int8_t a[N];
        for (int r = 0; r < N; r++) a[r] = (int8_t)(rand() % 256) - 128;
        int en_v = rand() & 1;
        int clr_v = rand() & 1;
        ref_step(a, W, en_v, clr_v);
        check(a, en_v, clr_v, ref_out, ref_ovf);
    }

    printf("tb_mac_array: tests=%lld errors=%lld seed=%u N=%d\n",
           (long long)tests, (long long)errors, seed, N);
    if (errors == 0) printf("tb_mac_array: ALL PASS\n");
    else printf("tb_mac_array: FAIL\n");

    delete dut;
    return (errors == 0) ? 0 : 1;
}
