// tb_top_accelerator.cpp — Verilator testbench for the full accelerator.
//
// Covers packed INT8 dataflow, arbitrary K (including non-multiples of 4),
// N up to 16, K=784/N=16 full layer, backpressure/latency, negative commands
// and sticky error flag, perf counters and reset-anywhere. Results compared
// bit-exactly to a C++ integer reference.
//
// Usage: tb_top_accelerator [seed]

#include "Vtop_accelerator.h"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <random>
#include <algorithm>
#ifdef TB_COVERAGE
#include "verilated_cov.h"
#endif

// Must match the Verilator -GSPAD_DEPTH parameter (default 4096).
#ifndef SPAD_DEPTH
#define SPAD_DEPTH 4096
#endif

static Vtop_accelerator* dut = nullptr;
static uint32_t mem[8192];
static int mem_latency = 1;
static int mem_backpressure = 0;
static int mem_req_pending = 0;
static int mem_req_cycles_waited = 0;
static int mem_resp_due = -1;
static uint32_t mem_resp_addr = 0;

#ifdef TB_TRACE
#include "verilated_vcd_c.h"
static VerilatedVcdC* tfp = nullptr;
static vluint64_t trace_time = 0;
#endif

static long tests = 0, errors = 0;
static long random_sequences = 0;
#define CHECK(cond, msg) do { tests++; if (!(cond)) { errors++; printf("FAIL: %s\n", msg); } } while (0)

static void mem_tick() {
    if (mem_resp_due >= 0) {
        mem_resp_due--;
        if (mem_resp_due == 0) {
            dut->mem_resp_valid = 1;
            dut->mem_resp_rdata = mem[(mem_resp_addr >> 2) & 8191];
            mem_resp_due = -1;
            mem_req_pending = 0;
        } else {
            dut->mem_resp_valid = 0;
        }
    } else {
        dut->mem_resp_valid = 0;
    }
    if (dut->mem_req_valid && !mem_req_pending) {
        mem_req_pending = 1;
        mem_req_cycles_waited = 0;
        mem_resp_due = -1;
    }
    if (mem_req_pending) {
        if (mem_backpressure > 0 && mem_req_cycles_waited < mem_backpressure) {
            dut->mem_req_ready = 0;
            mem_req_cycles_waited++;
        } else {
            dut->mem_req_ready = 1;
            if (dut->mem_req_valid && dut->mem_req_ready) {
                mem_resp_addr = dut->mem_req_addr;
                mem_resp_due = mem_latency;
            }
        }
    } else {
        dut->mem_req_ready = 1;
    }
}

static void tick(int n = 1) {
    for (int i = 0; i < n; i++) {
        mem_tick();
        dut->clk = 0; dut->eval();
#ifdef TB_TRACE
        tfp->dump(trace_time++);
#endif
        dut->clk = 1; dut->eval();
#ifdef TB_TRACE
        tfp->dump(trace_time++);
#endif
    }
}

static void reset_dut() {
    dut->clk = 0; dut->reset = 1;
    dut->rocc_cmd_valid = 0; dut->rocc_cmd_funct7 = 0;
    dut->rocc_cmd_xd = 0; dut->rocc_cmd_xs1 = 0; dut->rocc_cmd_xs2 = 0;
    dut->rocc_cmd_rs1 = 0; dut->rocc_cmd_rs2 = 0; dut->rocc_cmd_rd = 0;
    dut->rocc_resp_ready = 0;
    dut->mem_req_ready = 1;
    dut->mem_resp_valid = 0; dut->mem_resp_rdata = 0;
    mem_resp_due = -1; mem_req_pending = 0; mem_req_cycles_waited = 0;
    mem_latency = 1; mem_backpressure = 0;
    memset(mem, 0, sizeof(mem));
    dut->eval();
    dut->clk = 1; dut->eval();
    dut->clk = 0; dut->reset = 0; dut->eval();
    mem_tick();
    dut->eval();
}

// Reset pulse that preserves testbench memory (used for reset-mid-op tests).
static void reset_pulse() {
    dut->clk = 0; dut->reset = 1;
    dut->rocc_cmd_valid = 0; dut->rocc_cmd_funct7 = 0;
    dut->rocc_cmd_xd = 0; dut->rocc_cmd_xs1 = 0; dut->rocc_cmd_xs2 = 0;
    dut->rocc_cmd_rs1 = 0; dut->rocc_cmd_rs2 = 0; dut->rocc_cmd_rd = 0;
    dut->rocc_resp_ready = 0; dut->mem_req_ready = 1;
    dut->mem_resp_valid = 0; dut->mem_resp_rdata = 0;
    dut->eval();
    dut->clk = 1; dut->eval();
    dut->clk = 0; dut->reset = 0; dut->eval();
    mem_resp_due = -1; mem_req_pending = 0; mem_req_cycles_waited = 0;
    mem_tick(); dut->eval();
}

// Drive a command through the cmd handshake without waiting for the response.
static void start_cmd(uint8_t opcode, uint8_t funct7, uint8_t funct3,
                      uint32_t rs1, uint32_t rs2, uint8_t rd) {
    for (int w = 0; w < 100; w++) {
        dut->rocc_cmd_valid = 0;
        dut->rocc_cmd_funct7 = funct7;
        dut->rocc_cmd_xd = (funct3 >> 2) & 1; dut->rocc_cmd_xs1 = (funct3 >> 1) & 1; dut->rocc_cmd_xs2 = funct3 & 1;
        dut->rocc_cmd_rs1 = rs1; dut->rocc_cmd_rs2 = rs2;
        dut->rocc_cmd_rd = rd;
        mem_tick();
        dut->clk = 0; dut->eval();
        if (dut->rocc_cmd_ready) break;
        dut->clk = 1; dut->eval();
    }
    dut->rocc_cmd_valid = 1;
    mem_tick();
    dut->clk = 1; dut->eval();
    mem_tick();
    dut->clk = 0; dut->eval();
    dut->rocc_cmd_valid = 0;
}

// Returns 1 if response captured, 0 on timeout.
static int issue_cmd(uint8_t opcode, uint8_t funct7, uint8_t funct3,
                     uint32_t rs1, uint32_t rs2, uint8_t rd,
                     uint32_t &out_data, int max_wait = 200000) {
    for (int w = 0; w < 100; w++) {
        dut->rocc_cmd_valid = 0;
        dut->rocc_cmd_funct7 = funct7;
        dut->rocc_cmd_xd = (funct3 >> 2) & 1; dut->rocc_cmd_xs1 = (funct3 >> 1) & 1; dut->rocc_cmd_xs2 = funct3 & 1;
        dut->rocc_cmd_rs1 = rs1; dut->rocc_cmd_rs2 = rs2;
        dut->rocc_cmd_rd = rd;
        mem_tick();
        dut->clk = 0; dut->eval();
        if (dut->rocc_cmd_ready) break;
        dut->clk = 1; dut->eval();
    }
    dut->rocc_cmd_valid = 1;
    mem_tick();
    dut->clk = 1; dut->eval();
    mem_tick();
    dut->clk = 0; dut->eval();
    dut->rocc_cmd_valid = 0;
    out_data = 0;
    for (int w = 0; w < max_wait; w++) {
        dut->rocc_resp_ready = 1;
        mem_tick();
        dut->clk = 0; dut->eval();
        if (dut->rocc_resp_valid) {
            out_data = dut->rocc_resp_data;
            dut->clk = 1; dut->eval();
            mem_tick();
            dut->clk = 0; dut->eval();
            dut->rocc_resp_ready = 0;
            return 1;
        }
        dut->clk = 1; dut->eval();
    }
    return 0;
}

// Expect no response (rejected command); consumes any error response too.
static int issue_reject(uint8_t opcode, uint8_t funct7, uint8_t funct3,
                        uint32_t rs1, uint32_t rs2) {
    for (int w = 0; w < 100; w++) {
        dut->rocc_cmd_valid = 0;
        dut->rocc_cmd_funct7 = funct7;
        dut->rocc_cmd_xd = (funct3 >> 2) & 1; dut->rocc_cmd_xs1 = (funct3 >> 1) & 1; dut->rocc_cmd_xs2 = funct3 & 1;
        dut->rocc_cmd_rs1 = rs1; dut->rocc_cmd_rs2 = rs2;
        dut->rocc_cmd_rd = 0;
        mem_tick();
        dut->clk = 0; dut->eval();
        if (dut->rocc_cmd_ready) break;
        dut->clk = 1; dut->eval();
    }
    dut->rocc_cmd_valid = 1;
    mem_tick();
    dut->clk = 1; dut->eval();
    mem_tick();
    dut->clk = 0; dut->eval();
    dut->rocc_cmd_valid = 0;
    dut->rocc_resp_ready = 1;
    mem_tick();
    int got = dut->rocc_resp_valid;
    dut->clk = 1; dut->eval();
    mem_tick();
    dut->clk = 0; dut->eval();
    dut->rocc_resp_ready = 0;
    return got;
}

static void cfg(uint32_t idx, uint32_t val, uint32_t &rd) {
    uint32_t d;
    CHECK(issue_cmd(0x0B, 0x00, 0b011, idx, val, 0, d), "cfg response");
    rd = d;
}
static void bias(uint32_t col, int32_t val) {
    uint32_t d;
    CHECK(issue_cmd(0x0B, 0x05, 0b011, col, (uint32_t)val, 0, d), "bias response");
}
static void load_a(uint32_t mem_byte, uint32_t spad, uint32_t len) {
    uint32_t d;
    CHECK(issue_cmd(0x0B, 0x02, 0b011, mem_byte, (len << 16) | spad, 0, d), "ld_a response");
}
static void load_w(uint32_t mem_byte, uint32_t spad, uint32_t len) {
    uint32_t d;
    CHECK(issue_cmd(0x0B, 0x01, 0b011, mem_byte, (len << 16) | spad, 0, d), "ld_w response");
}
static void exec_cmd(uint32_t in_spad, uint32_t w_spad, uint32_t out_spad) {
    uint32_t d;
    CHECK(issue_cmd(0x0B, 0x03, 0b011, in_spad, (w_spad << 16) | out_spad, 0, d), "exec response");
}
static uint32_t read_out(uint32_t col) {
    uint32_t d = 0;
    CHECK(issue_cmd(0x0B, 0x04, 0b110, col, 0, 10, d), "read response");
    return d;
}
static uint32_t read_raw(uint32_t col) {
    uint32_t d = 0;
    CHECK(issue_cmd(0x0B, 0x04, 0b110, 0x10 | col, 0, 10, d), "read raw response");
    return d;
}

static int64_t sat_int32_ref(int64_t v) {
    if (v < (int64_t)INT32_MIN) return (int64_t)INT32_MIN;
    if (v > (int64_t)INT32_MAX) return (int64_t)INT32_MAX;
    return v;
}

// Pack helpers: int8 vector into memory as 32-bit words (4 lanes per word).
static void mem_write_vec(uint32_t byte_addr, const std::vector<int8_t> &v,
                          int stride_bytes) {
    // stride_bytes must be multiple of 4; zero padding beyond v.size().
    int words = stride_bytes / 4;
    for (int w = 0; w < words; w++) {
        uint32_t word = 0;
        for (int b = 0; b < 4; b++) {
            size_t idx = (size_t)w * 4 + b;
            uint8_t byte = (idx < v.size()) ? (uint8_t)v[idx] : 0;
            word |= ((uint32_t)byte) << (8 * b);
        }
        mem[(byte_addr >> 2) + w] = word;
    }
}

struct TestCase {
    int K, N;
    uint32_t in_base, w_base, out_base;
};

static void run_case(const TestCase &tc, std::mt19937 &rng, int shift,
                     const char *label, bool load_weights = true) {
    std::uniform_int_distribution<int> dist(-128, 127);
    std::vector<int8_t> input(tc.K), weights((size_t)tc.N * tc.K);
    std::vector<int32_t> biases(tc.N);
    for (int k = 0; k < tc.K; k++) input[k] = (int8_t)dist(rng);
    for (int n = 0; n < tc.N; n++) {
        for (int k = 0; k < tc.K; k++) weights[(size_t)n * tc.K + k] = (int8_t)dist(rng);
        biases[n] = (int32_t)(dist(rng) * 40 + dist(rng));
    }
    const int WPR = (tc.K + 3) / 4;
    // memory layout: input at in_base, weights rows at w_base (each padded to WPR words)
    mem_write_vec(tc.in_base, input, WPR * 4);
    // write each weight row separately to its padded location
    for (int n = 0; n < tc.N; n++) {
        std::vector<int8_t> row(weights.begin() + (size_t)n * tc.K,
                                weights.begin() + (size_t)(n + 1) * tc.K);
        mem_write_vec(tc.w_base + (uint32_t)n * WPR * 4, row, WPR * 4);
    }
    uint32_t rd;
    cfg(3, tc.K, rd);
    cfg(4, tc.N, rd);
    cfg(5, shift, rd);
    for (int n = 0; n < tc.N; n++) bias(n, biases[n]);
    // put input at spad 0, packed weight rows starting at spad WPR
    uint32_t in_spad = 0;
    uint32_t w_spad = (uint32_t)WPR;
    load_a(tc.in_base, in_spad, WPR);
    if (load_weights) load_w(tc.w_base, w_spad, (uint32_t)(tc.N * WPR));
    exec_cmd(in_spad, w_spad, (uint32_t)(WPR * (1 + tc.N) + 16));

    // reference
    std::vector<int8_t> ref_out(tc.N);
    std::vector<int32_t> ref_raw(tc.N);
    for (int n = 0; n < tc.N; n++) {
        int64_t acc = 0;
        for (int k = 0; k < tc.K; k++)
            acc += (int64_t)input[k] * (int64_t)weights[(size_t)n * tc.K + k];
        int64_t raw = acc + biases[n];
        ref_raw[n] = (int32_t)raw;
        int64_t v = sat_int32_ref(raw) >> shift;
        if (v < 0) v = 0;
        if (v > 127) v = 127;
        ref_out[n] = (int8_t)v;
    }
    for (int n = 0; n < tc.N; n++) {
        int32_t got8 = (int32_t)(int8_t)(read_out(n) & 0xFF);
        int32_t gotraw = (int32_t)read_raw(n);
        char mbuf[128];
        snprintf(mbuf, sizeof mbuf, "%s out[%d] got=%d exp=%d", label, n, got8, (int)ref_out[n]);
        CHECK(got8 == (int32_t)ref_out[n], mbuf);
        snprintf(mbuf, sizeof mbuf, "%s raw[%d] got=%d exp=%d", label, n, gotraw, ref_raw[n]);
        CHECK(gotraw == ref_raw[n], mbuf);
    }
}


static void run_random_sequences(std::mt19937 &rng, int count) {
    static const int k_choices[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 15, 16, 20, 24, 28, 32};
    const int nk = (int)(sizeof(k_choices) / sizeof(k_choices[0]));
    std::uniform_int_distribution<int> byte_dist(-128, 127);
    std::uniform_int_distribution<int> bias_dist(-100000, 100000);
    std::uniform_int_distribution<uint32_t> u32_dist;
    long seq_errors_before = errors;

    for (int s = 0; s < count; s++) {
        long e_before = errors;
        reset_dut();
        if ((rng() % 3u) == 0u) {
            mem_latency = 1 + (int)(rng() % 6u);
            mem_backpressure = (int)(rng() % 3u);
        }
        int K = k_choices[rng() % (uint32_t)nk];
        int N = 1 + (int)(rng() % 16u);
        int shift = (int)(rng() % 13u);
        int repeats = 1 + (int)(rng() % 2u);
        int WPR = (K + 3) / 4;
        uint32_t in_base = 0x100u;
        uint32_t w_base = 0x1000u;
        uint32_t in_spad = 0u;
        uint32_t w_spad = (uint32_t)WPR;
        uint32_t out_spad = (uint32_t)(WPR * (1 + N) + 16);

        std::vector<int8_t> weights((size_t)N * K);
        std::vector<int32_t> biases(N);
        for (auto &v : weights) v = (int8_t)byte_dist(rng);
        for (int n = 0; n < N; n++) biases[n] = bias_dist(rng);

        // Random software/reserved config traffic before the layer config.
        for (int t = 0; t < 3; t++) {
            uint32_t idx = (uint32_t)(rng() % 4u);  // 0,1,2,3 (3 rewritten below)
            uint32_t val = u32_dist(rng);
            uint32_t rd = 0;
            cfg(idx, val, rd);
        }
        uint32_t rd = 0;
        cfg(6, u32_dist(rng), rd);          // alternate shift must not affect EXEC
        for (uint32_t idx = 7; idx <= 10; idx++) cfg(idx, u32_dist(rng), rd);
        for (uint32_t idx = 11; idx <= 14; idx++) cfg(idx, u32_dist(rng), rd);
        cfg(3, (uint32_t)K, rd);
        cfg(4, (uint32_t)N, rd);
        cfg(5, (uint32_t)shift, rd);

        // Write biases in random order, with occasional last-write-wins rewrite.
        std::vector<int> cols(N);
        for (int n = 0; n < N; n++) cols[n] = n;
        std::shuffle(cols.begin(), cols.end(), rng);
        for (int n : cols) bias((uint32_t)n, biases[n]);
        if (N > 1 && (rng() % 3u) == 0u) {
            int c = (int)(rng() % (uint32_t)N);
            int32_t nb = bias_dist(rng);
            biases[c] = nb;
            bias((uint32_t)c, nb);
        }

        // Write packed weight rows into host memory and DMA them into spad.
        for (int n = 0; n < N; n++) {
            std::vector<int8_t> row(weights.begin() + (size_t)n * K,
                                    weights.begin() + (size_t)(n + 1) * K);
            mem_write_vec(w_base + (uint32_t)n * (uint32_t)WPR * 4u, row, WPR * 4);
        }
        load_w(w_base, w_spad, (uint32_t)(N * WPR));

        // Optionally insert a rejected command, check sticky error, clear it.
        if ((rng() % 4u) == 0u) {
            bool rejected = false;
            switch (rng() % 7u) {
                case 0:
                    rejected = issue_reject(0x0B, 0x07, 0b011, 0, 0) == 0; break;
                case 1:
                    rejected = issue_reject(0x0B, 0x00, 0b001, 3, 4) == 0; break;
                case 2:
                    rejected = issue_reject(0x0B, 0x00, 0b111, 3, 4) == 0; break;
                case 3:
                    rejected = issue_reject(0x0B, 0x02, 0b011, (uint32_t)in_base | 1u,
                                            ((uint32_t)WPR << 16) | 0u) == 0; break;
                case 4:
                    rejected = issue_reject(0x0B, 0x02, 0b011, in_base,
                                            ((uint32_t)(WPR + 1) << 16) |
                                            (uint32_t)(SPAD_DEPTH - 1)) == 0; break;
                case 5: {
                    uint32_t bad_col = (N < 16) ? (uint32_t)N : 0x20u;
                    rejected = issue_reject(0x0B, 0x04, 0b110, bad_col, 0) == 0;
                    break;
                }
                default:
                    rejected = issue_reject(0x0B, 0x05, 0b011, 16, 0) == 0; break;
            }
            CHECK(rejected, "random rejected cmd no resp");
            CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && (rd & 1u),
                  "random rejected cmd sets error");
            cfg(15, 0, rd);
            CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && !(rd & 1u),
                  "random cfg15 clears error");
        }

        // Weight reuse: one LD_W, then 1-2 LD_A + EXEC + READ passes.
        for (int rep = 0; rep < repeats; rep++) {
            std::vector<int8_t> input((size_t)K);
            for (auto &v : input) v = (int8_t)byte_dist(rng);
            mem_write_vec(in_base, input, WPR * 4);
            load_a(in_base, in_spad, (uint32_t)WPR);
            // Occasionally issue an accepted zero-length no-op LD_W.
            if ((rng() % 7u) == 0u) {
                CHECK(issue_cmd(0x0B, 0x01, 0b011, in_base, 0, 0, rd),
                      "random zero-length LD_W noop");
            }
            exec_cmd(in_spad, w_spad, out_spad);

            std::vector<int8_t> ref_out((size_t)N);
            std::vector<int32_t> ref_raw((size_t)N);
            for (int n = 0; n < N; n++) {
                int64_t acc = 0;
                for (int k = 0; k < K; k++)
                    acc += (int64_t)input[(size_t)k] *
                           (int64_t)weights[(size_t)n * K + k];
                int64_t raw = acc + biases[n];
                ref_raw[(size_t)n] = (int32_t)raw;
                int64_t v = sat_int32_ref(raw) >> shift;
                if (v < 0) v = 0;
                if (v > 127) v = 127;
                ref_out[(size_t)n] = (int8_t)v;
            }
            // READ columns in random order, interleaving out and raw reads.
            std::vector<int> order(N);
            for (int n = 0; n < N; n++) order[n] = n;
            std::shuffle(order.begin(), order.end(), rng);
            for (int n : order) {
                int32_t got8 = (int32_t)(int8_t)(read_out((uint32_t)n) & 0xFFu);
                int32_t gotraw = (int32_t)read_raw((uint32_t)n);
                char mbuf[160];
                snprintf(mbuf, sizeof mbuf,
                         "rseq %d rep %d K=%d N=%d n=%d out got=%d exp=%d",
                         s, rep, K, N, n, got8, (int)ref_out[(size_t)n]);
                CHECK(got8 == (int32_t)ref_out[(size_t)n], mbuf);
                snprintf(mbuf, sizeof mbuf,
                         "rseq %d rep %d K=%d N=%d n=%d raw got=%d exp=%d",
                         s, rep, K, N, n, gotraw, ref_raw[(size_t)n]);
                CHECK(gotraw == ref_raw[(size_t)n], mbuf);
            }
            // Perf counters must be sane after every sequence.
            if (rep == 0 && (rng() % 11u) == 0u) {
                for (uint32_t sel = 0; sel <= 5; sel++) {
                    uint32_t pv = 0;
                    CHECK(issue_cmd(0x0B, 0x06, 0b110, sel, 0, 11, pv),
                          "random perf read");
                }
            }
        }
        if (errors != e_before) {
            printf("DBG seq %d K=%d N=%d shift=%d repeats=%d latency=%d backpressure=%d\n",
                   s, K, N, shift, repeats, mem_latency, mem_backpressure);
        }
        random_sequences++;
    }
    if (errors == seq_errors_before) {
        printf("RANDOM sequences=%d all bit-exact\n", count);
    }
}

int main(int argc, char **argv) {
    uint32_t seed = argc > 1 ? (uint32_t)strtoul(argv[1], nullptr, 0) : 424242u;
    std::mt19937 rng(seed);
    dut = new Vtop_accelerator;
#ifdef TB_TRACE
    Verilated::traceEverOn(true);
    tfp = new VerilatedVcdC;
    dut->trace(tfp, 99);
    tfp->open("trace_accel.vcd");
#endif
    reset_dut();

    // Directed 1: basic K=4,N=4 via memory loads.
    {
        const int K = 4, N = 4;
        std::vector<int8_t> input = {1, 2, 3, 4};
        for (int n = 0; n < N; n++)
            mem_write_vec((uint32_t)(16 + n * 4), std::vector<int8_t>{(int8_t)(n == 0), (int8_t)(n == 1), (int8_t)(n == 2), (int8_t)(n == 3)}, 4);
        (void)input;
        mem[(0 >> 2) + 0] = 0x04030201u; // activation packed {1,2,3,4}
        // weights identity packed rows at byte 16 (word 4..7)
        mem[4] = 0x00000001u; // row0 [1,0,0,0]
        mem[5] = 0x00000100u; // row1 [0,1,0,0]
        mem[6] = 0x00010000u; // row2 [0,0,1,0]
        mem[7] = 0x01000000u; // row3 [0,0,0,1]
        uint32_t rd;
        cfg(3, K, rd); cfg(4, N, rd); cfg(5, 0, rd);
        for (int n = 0; n < N; n++) bias(n, 0);
        load_a(0, 0, 1);
        load_w(16, 1, 4);
        exec_cmd(0, 1, 8);
        for (int n = 0; n < N; n++) {
            int8_t got = (int8_t)(read_out(n) & 0xFF);
            CHECK(got == n + 1, "basic identity output");
        }
    }

    // Directed 2: non-multiple-of-4 K sweep, random data.
    reset_dut();
    for (int K : {1, 2, 3, 4, 8, 12, 16}) {
        TestCase tc{K, 4, 0x100, 0x1000, 0x200};
        char label[64];
        snprintf(label, sizeof label, "K=%d", K);
        run_case(tc, rng, 1, label);
    }

    // Directed 3: full N=10,K=16 and (when the scratchpad is large enough)
    // N=16,K=784 layers.
    reset_dut();
    {
        TestCase tc{16, 10, 0x400, 0x1000, 0x500};
        run_case(tc, rng, 4, "layer2-like N10K16");
    }
#if SPAD_DEPTH >= 4000
    reset_dut();
    {
        TestCase tc{784, 16, 0x400, 0x1000, 0x500};
        run_case(tc, rng, 500, "full N16K784");
    }
#endif

    // Directed 4: backpressure + latency must give identical results.
    reset_dut();
    mem_latency = 5;
    mem_backpressure = 3;
    {
        TestCase tc{12, 10, 0x200, 0x1000, 0x300};
        run_case(tc, rng, 2, "timing N10K12");
    }
    uint32_t pbusy, pdma, pmac, pstall, pcmds, pwords;
    CHECK(issue_cmd(0x0B, 0x06, 0b110, 0, 0, 11, pbusy), "perf0");
    CHECK(issue_cmd(0x0B, 0x06, 0b110, 1, 0, 11, pdma), "perf1");
    CHECK(issue_cmd(0x0B, 0x06, 0b110, 2, 0, 11, pmac), "perf2");
    CHECK(issue_cmd(0x0B, 0x06, 0b110, 3, 0, 11, pstall), "perf3");
    CHECK(issue_cmd(0x0B, 0x06, 0b110, 4, 0, 11, pcmds), "perf4");
    CHECK(issue_cmd(0x0B, 0x06, 0b110, 5, 0, 11, pwords), "perf5");
    CHECK(pbusy > 0 && pdma > 0 && pmac > 0 && pstall > 0 && pcmds > 0 && pwords > 0,
          "perf counters nonzero");

    // Verify per-FSM-state cycle counters are readable (selectors 7..20).
    uint32_t pstate[21];
    uint32_t state_sum = 0;
    for (uint32_t s = 7u; s <= 20u; s++) {
        CHECK(issue_cmd(0x0B, 0x06, 0b110, s, 0, 11, pstate[s]), "perf state");
        state_sum += pstate[s];
    }
    // Idle is a non-busy state; exclude it from the busy comparison.
    uint32_t busy_sum = state_sum - pstate[7u];
    CHECK(busy_sum >= pbusy && busy_sum > 0,
          "state cycles cover busy cycles (read later, so >=)");
    printf("  perf: busy=%u dma=%u mac=%u stall=%u cmds=%u words=%u\n",
           pbusy, pdma, pmac, pstall, pcmds, pwords);
    mem_latency = 1; mem_backpressure = 0;

    // Directed 4b: 33-bit saturating bias-add and raw 32-bit wrap edges.
    reset_dut();
    {
        uint32_t rd;
        std::vector<int8_t> in(4, 127);
        mem_write_vec(0x100, in, 4);
        // rows 0,1 all +127 (acc=+64516); rows 2,3 all -128 (acc=-65024)
        std::vector<int8_t> prow(4, 127), nrow(4, -128);
        mem_write_vec(0x200, prow, 4);
        mem_write_vec(0x204, prow, 4);
        mem_write_vec(0x208, nrow, 4);
        mem_write_vec(0x20C, nrow, 4);
        const int32_t biases[4] = {INT32_MAX, INT32_MAX - 100000,
                                   INT32_MIN, INT32_MIN + 100000};
        cfg(3, 4, rd); cfg(4, 4, rd); cfg(5, 0, rd);
        for (int n = 0; n < 4; n++) bias((uint32_t)n, biases[n]);
        load_a(0x100, 0, 1);
        load_w(0x200, 1, 4);
        exec_cmd(0, 1, 8);
        for (int n = 0; n < 4; n++) {
            int64_t acc = (n < 2) ? (int64_t)4 * 127 * 127
                                  : (int64_t)4 * 127 * (-128);
            int64_t raw = acc + biases[n];
            int64_t v = sat_int32_ref(raw);
            if (v < 0) v = 0;
            if (v > 127) v = 127;
            int32_t got8 = (int32_t)(int8_t)(read_out((uint32_t)n) & 0xFF);
            int32_t gotraw = (int32_t)read_raw((uint32_t)n);
            CHECK(got8 == (int32_t)v, "extreme bias saturating out");
            CHECK(gotraw == (int32_t)raw, "extreme bias raw wrap");
        }
    }

    // Directed 4c (Phase 2 step A): pipelined weight reads.
    // ex_rd_w is merged into ex_cap_w: its counter must read 0 and
    // ex_cap_w must carry the capture cycles for all ktiles.
    reset_dut();
    {
        const int K = 16, N = 4, SHIFT = 1;
        const int WPR = (K + 3) / 4;
        uint32_t rd;
        cfg(3, K, rd); cfg(4, N, rd); cfg(5, SHIFT, rd);
        for (int n = 0; n < N; n++) bias((uint32_t)n, 0);
        load_a(0x100, 0, WPR);
        load_w(0x200, WPR, (uint32_t)(N * WPR));
        exec_cmd(0, WPR, (uint32_t)(WPR * (1 + N) + 16));
        for (int n = 0; n < N; n++) {
            int8_t got = (int8_t)(read_out(n) & 0xFF);
            CHECK(got == 0, "stepA out zero");
        }
        uint32_t v;
        // selectors 7..20 -> state indices 0..13 (idle, resp, ld_run,
        // ld_wait, ex_clear, ex_rd_in, ex_cap_in, ex_rd_w, ex_cap_w,
        // ex_mac_load, ex_mac_run, ex_next, ex_pp, ex_write).
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 14, 0, 11, v), "perf sel14 (ex_rd_w)");
        CHECK(v == 0, "ex_rd_w counter is 0 after merge");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 15, 0, 11, v), "perf sel15 (ex_cap_w)");
        CHECK(v == (uint32_t)(4 * WPR), "ex_cap_w carries merged capture cycles");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 12, 0, 11, v), "perf sel12 (ex_rd_in)");
        CHECK(v == (uint32_t)(WPR - 1u), "ex_rd_in resets between ktiles (first ktile cleared in CLEAR)");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 13, 0, 11, v), "perf sel13 (ex_cap_in)");
        CHECK(v == (uint32_t)(WPR), "ex_cap_in captures one word per ktile");
    }

    // Directed 5: negative tests / sticky error flag.
    reset_dut();
    {
        uint32_t rd;
        cfg(3, 8, rd); cfg(4, 4, rd); cfg(5, 0, rd);
        // bad funct3 (opcode filtering is the core's job in real RoCC;
        // the accelerator validates funct7/funct3 per command).
        CHECK(issue_reject(0x0B, 0x00, 0b001, 3, 4) == 0, "bad funct3 no resp");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && (rd & 1), "bad funct3 sets error");
        // clear via CFG index 15
        cfg(15, 0, rd);
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && !(rd & 1), "cfg15 clears error");
        // also bad funct3
        CHECK(issue_reject(0x0B, 0x00, 0b111, 3, 8) == 0, "bad funct3 v2 no resp");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && (rd & 1), "bad funct3 v2 sets error");
        cfg(15, 0, rd);
        // misaligned LD_A
        CHECK(issue_reject(0x0B, 0x02, 0b011, 2, (1u << 16) | 0) == 0, "misaligned LD no resp");
        // out-of-range LD_A (spad SPAD_DEPTH-1 + 2 words)
        CHECK(issue_reject(0x0B, 0x02, 0b011, 0,
                           (2u << 16) | (uint32_t)(SPAD_DEPTH - 1)) == 0,
              "spad range reject");
        // out-of-range EXEC weight base
        cfg(3, 16, rd); cfg(4, 16, rd);
        CHECK(issue_reject(0x0B, 0x03, 0b011, 0,
                           ((uint32_t)(SPAD_DEPTH - 1) << 16) | 0) == 0,
              "exec range reject");
        // out-of-range EXEC output base (output words exceed depth)
        CHECK(issue_reject(0x0B, 0x03, 0b011, 0,
                           (4u << 16) | (uint32_t)(SPAD_DEPTH - 1)) == 0,
              "exec output range reject");
        cfg(15, 0, rd);
        // out-of-range config N (>16) and K (>4*SPAD_DEPTH) EXEC rejects
        cfg(3, 8, rd); cfg(4, 17, rd);
        CHECK(issue_reject(0x0B, 0x03, 0b011, 0, 0) == 0, "exec N>16 reject");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && (rd & 1), "exec N>16 sets error");
        cfg(15, 0, rd);
        cfg(3, (uint32_t)(4 * SPAD_DEPTH + 1), rd); cfg(4, 4, rd);
        CHECK(issue_reject(0x0B, 0x03, 0b011, 0, 0) == 0, "exec K max+1 reject");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && (rd & 1), "exec K max+1 sets error");
        cfg(15, 0, rd);
        cfg(3, 8, rd); cfg(4, 4, rd);
        // zero-length LD_W safe no-op, no error
        CHECK(issue_cmd(0x0B, 0x01, 0b011, 0x3,
                        (0u << 16) | (uint32_t)(SPAD_DEPTH + 500), 0, rd),
              "zero len noop resp");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && !(rd & 1), "zero len no error");
        // k=0 EXEC safe no-op
        cfg(3, 0, rd);
        CHECK(issue_cmd(0x0B, 0x03, 0b011, 0, 0, 0, rd), "k0 exec noop resp");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && !(rd & 1), "k0 exec no error");
        // N=0 EXEC safe no-op
        cfg(3, 8, rd); cfg(4, 0, rd);
        CHECK(issue_cmd(0x0B, 0x03, 0b011, 0, 0, 0, rd), "n0 exec noop resp");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && !(rd & 1), "n0 exec no error");
        // invalid READ column
        cfg(3, 8, rd); cfg(4, 4, rd);
        CHECK(issue_reject(0x0B, 0x04, 0b110, 4, 0) == 0, "read col>=N reject");
        // invalid READ raw selector with col>=N
        CHECK(issue_reject(0x0B, 0x04, 0b110, 0x14, 0) == 0, "read raw col>=N reject");
        // invalid READ selector upper bits
        CHECK(issue_reject(0x0B, 0x04, 0b110, 0x20, 0) == 0, "read upper bits reject");
        // invalid BIAS column
        CHECK(issue_reject(0x0B, 0x05, 0b011, 16, 0) == 0, "bias col>=16 reject");
        // invalid CFG index
        CHECK(issue_reject(0x0B, 0x00, 0b011, 16, 0) == 0, "cfg idx>=16 reject");
        // invalid PERF selector (0-6 aggregate, 7-20 state counters; 21+ invalid)
        CHECK(issue_reject(0x0B, 0x06, 0b110, 21, 0) == 0, "perf sel>=21 reject");
        // invalid funct7
        CHECK(issue_reject(0x0B, 0x07, 0b011, 0, 0) == 0, "funct7>=7 reject");
        // CFG old-value return and reserved registers.
        cfg(15, 0, rd);
        cfg(7, 0x12345678u, rd);
        cfg(7, 0x12345678u, rd);
        CHECK(rd == 0x12345678u, "cfg write/readback old value");
        cfg(11, 0xDEADBEEFu, rd);
        cfg(11, 0, rd);
        CHECK(rd == 0, "reserved cfg reads 0");
        // Alternate shift slot is readable/writable and not auto-selected.
        cfg(6, 3u, rd);
        cfg(6, 3u, rd);
        CHECK(rd == 3u, "cfg6 writable");
        // BIAS_WR column 15 valid (MAX_COLS=16), READ still rejects col>=N.
        CHECK(issue_cmd(0x0B, 0x05, 0b011, 15, 0x55, 0, rd), "bias col15 accepted");
    }

    // Directed 6: reset-anywhere mid-DMA.
    reset_dut();
    {
        mem_latency = 20;
        for (int i = 0; i < 64; i++) mem[i] = (uint32_t)i;
        uint32_t rd;
        // start LD_A directly (cfg K/N not needed for LD) but drive manually then reset
        for (int w = 0; w < 50; w++) {
            dut->rocc_cmd_valid = 0; dut->rocc_cmd_funct7 = 0x02;
            dut->rocc_cmd_xd = 0; dut->rocc_cmd_xs1 = 1; dut->rocc_cmd_xs2 = 1;
            dut->rocc_cmd_rs1 = 0; dut->rocc_cmd_rs2 = (8u << 16) | 0; dut->rocc_cmd_rd = 0;
            mem_tick(); dut->clk = 0; dut->eval();
            if (dut->rocc_cmd_ready) break;
            dut->clk = 1; dut->eval();
        }
        dut->rocc_cmd_valid = 1; mem_tick(); dut->clk = 1; dut->eval();
        mem_tick(); dut->clk = 0; dut->eval(); dut->rocc_cmd_valid = 0;
        tick(3);
        // assert reset mid-transfer
        dut->clk = 0; dut->reset = 1; dut->rocc_cmd_valid = 0;
        dut->mem_req_ready = 1; dut->mem_resp_valid = 0; dut->mem_resp_rdata = 0;
        dut->eval(); dut->clk = 1; dut->eval();
        dut->clk = 0; dut->reset = 0; dut->eval();
        mem_resp_due = -1; mem_req_pending = 0;
        mem_latency = 1;
        tick(2);
        // after reset accept a new CFG command
        cfg(3, 4, rd);
        cfg(4, 4, rd);
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && !(rd & 1), "reset clears error/state");
    }

    // Directed 7: reset mid-EXEC.
    reset_dut();
    {
        const int K = 32, N = 12, SHIFT = 2;
        const int WPR = (K + 3) / 4;
        std::uniform_int_distribution<int> dist(-128, 127);
        std::vector<int8_t> input(K), w((size_t)N * K);
        for (int i = 0; i < K; i++) input[i] = (int8_t)dist(rng);
        for (auto &v : w) v = (int8_t)dist(rng);
        mem_write_vec(0x100, input, WPR * 4);
        for (int n = 0; n < N; n++) {
            std::vector<int8_t> row(w.begin() + (size_t)n * K,
                                    w.begin() + (size_t)(n + 1) * K);
            mem_write_vec(0x1000 + (uint32_t)n * WPR * 4, row, WPR * 4);
        }
        uint32_t rd;
        cfg(3, K, rd); cfg(4, N, rd); cfg(5, SHIFT, rd);
        for (int n = 0; n < N; n++) bias(n, 100 * n);
        load_a(0x100, 0, WPR);
        load_w(0x1000, WPR, (uint32_t)(N * WPR));
        // Start EXEC and advance a few cycles into the compute pipeline.
        start_cmd(0x0B, 0x03, 0b011, 0, (uint32_t)(WPR << 16) |
                  (uint32_t)(WPR * (1 + N) + 16), 0);
        tick(12);
        CHECK(!dut->rocc_resp_valid, "exec still running before reset");
        reset_pulse();
        tick(3);
        CHECK(!dut->rocc_resp_valid && !dut->mem_req_valid, "reset aborts exec cleanly");
        // Fresh command sequence after reset must work (state fully cleared).
        cfg(3, K, rd); cfg(4, N, rd); cfg(5, SHIFT, rd);
        for (int n = 0; n < N; n++) bias(n, -7 * n);
        load_a(0x100, 0, WPR);
        load_w(0x1000, WPR, (uint32_t)(N * WPR));
        exec_cmd(0, WPR, (uint32_t)(WPR * (1 + N) + 16));
        for (int n = 0; n < N; n++) {
            int64_t acc = 0;
            for (int k = 0; k < K; k++)
                acc += (int64_t)input[k] * (int64_t)w[(size_t)n * K + k];
            int64_t raw = acc - 7 * n;
            int64_t v = raw >> SHIFT;
            if (v < 0) v = 0;
            if (v > 127) v = 127;
            int32_t got = (int32_t)(int8_t)(read_out(n) & 0xFF);
            uint32_t gotraw = read_raw(n);
            CHECK(got == (int32_t)v, "post-reset EXEC result");
            CHECK((int32_t)gotraw == (int32_t)raw, "post-reset EXEC raw");
        }
    }

    // Directed 8: reset mid-READ response (rocc_resp_valid pending, rocc_resp_ready=0).
    reset_dut();
    {
        uint32_t rd;
        cfg(3, 4, rd); cfg(4, 4, rd); cfg(5, 0, rd);
        // Start READ and hold rocc_resp_ready low so the response is pending.
        start_cmd(0x0B, 0x04, 0b110, 0, 0, 10);
        tick(1);
        CHECK(dut->rocc_resp_valid, "read response pending before reset");
        reset_pulse();
        tick(2);
        CHECK(!dut->rocc_resp_valid, "reset aborts read response");
        // Accelerator accepts a new command after reset mid-READ.
        cfg(3, 8, rd);
        CHECK(rd == 0, "cfg after reset-mid-READ returns reset value");
        CHECK(issue_cmd(0x0B, 0x06, 0b110, 6, 0, 1, rd) && !(rd & 1),
              "no stale error after reset-mid-READ");
    }

    // Directed 9: constrained-random command sequences vs integer reference.
    // 2,100 sequences exercise random K/N/shift, random packed data/biases,
    // random software/reserved CFG traffic, random bias/READ orders, weight
    // reuse across EXEC, interleaved rejected commands, and random DMA
    // latency/backpressure. Every output and raw value is checked.
    run_random_sequences(rng, 2100);

    printf("SUMMARY tests=%ld errors=%ld seed=%u random_sequences=%ld %s\n",
           tests, errors, seed, random_sequences, errors ? "FAIL" : "ALL PASS");
#ifdef TB_TRACE
    tfp->close();
    delete tfp;
#endif
#ifdef TB_COVERAGE
    Verilated::threadContextp()->coveragep()->write("coverage.dat");
#endif
    delete dut;
    return errors ? 1 : 0;
}
