// tb_system.cpp — Verilator full-system harness for RV32IM + RoCC SoC.
//
// Loads a bare-metal firmware image into the SoC unified memory and external
// instruction memory, streams batches of INT8 images into FW_INPUT_BASE,
// runs until the firmware writes the magic exit address, and dumps per-image
// predictions/logits/activations plus cycle and hardware perf counters.
//
// Usage:
//   tb_system --bin fw.bin --images imgs.i8 --latency 1 --out run.txt
//             [--nimages N] [--start-batch B] [--nbatches K]
//             [--max-cycles M] [--cycle-mode] [--tag NAME]
#include "Vtop.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static constexpr uint32_t FW_INPUT_BASE = 0x6000u;
static constexpr uint32_t FW_OUTPUT_BASE = 0x7000u;
static constexpr uint32_t FW_MAGIC_ADDR = 0x7FF0u;
static constexpr uint32_t FW_MAGIC_VAL = 0xD0E0BEEFu;
static constexpr uint32_t FW_CYCLE_START = 0x7FE4u;
static constexpr uint32_t FW_CYCLE_END = 0x7FE8u;
static constexpr uint32_t FW_BATCH = 4u;
static constexpr uint32_t FW_IMG_BYTES = 784u;

static Vtop *dut = nullptr;
static std::vector<uint32_t> imem;

static void die(const char *msg) {
    fprintf(stderr, "tb_system: %s\n", msg);
    exit(2);
}

static void tick_raw() {
    dut->clk = 0;
    dut->eval();
    dut->clk = 1;
    dut->eval();
}

static void mem_write_word(uint32_t word_addr, uint32_t data) {
    dut->tb_mem_we = 1;
    dut->tb_mem_waddr = word_addr;
    dut->tb_mem_wdata = data;
    tick_raw();
    dut->tb_mem_we = 0;
}

static uint32_t mem_read_word(uint32_t word_addr) {
    dut->tb_mem_raddr = word_addr;
    dut->eval();
    return dut->tb_mem_rdata;
}

static void load_program(const std::vector<uint8_t> &bin) {
    size_t words = (bin.size() + 3) / 4;
    if (words > imem.size()) {
        die("firmware image larger than memory");
    }
    for (size_t i = 0; i < imem.size(); i++) {
        uint32_t w = 0;
        for (int b = 0; b < 4; b++) {
            size_t idx = i * 4 + (size_t)b;
            if (idx < bin.size())
                w |= ((uint32_t)bin[idx]) << (8 * b);
        }
        imem[i] = w;
    }
    // Preload the same image into the internal data memory.
    for (size_t i = 0; i < words; i++) {
        mem_write_word((uint32_t)i, imem[i]);
    }
}

struct BatchResult {
    uint64_t cycles = 0;
    bool magic_seen = false;
    uint64_t start_cyc = 0;
    uint64_t end_cyc = 0;
    bool start_seen = false;
    bool end_seen = false;
};

static void write_image_words(const uint8_t *images, uint32_t nimg,
                              uint32_t img_offset) {
    uint32_t nbytes = nimg * FW_IMG_BYTES;
    uint32_t nwords = (nbytes + 3) / 4;
    for (uint32_t w = 0; w < nwords; w++) {
        uint32_t word = 0;
        for (uint32_t b = 0; b < 4; b++) {
            uint32_t byte_idx = w * 4 + b;
            uint8_t v = 0;
            if (byte_idx < nbytes) {
                uint32_t image_i = byte_idx / FW_IMG_BYTES;
                uint32_t within = byte_idx % FW_IMG_BYTES;
                v = images[(size_t)(img_offset + image_i) * FW_IMG_BYTES + within];
            }
            word |= ((uint32_t)v) << (8 * b);
        }
        mem_write_word((FW_INPUT_BASE >> 2) + w, word);
    }
}

static bool g_trace = false;
static uint64_t g_trace_start = 0;
static uint64_t g_trace_n = 200;

static BatchResult run_batch(uint64_t max_cycles) {
    BatchResult res;
    dut->reset = 1;
    dut->tb_mem_we = 0;
    dut->imem_rdata = 0;
    tick_raw();
    tick_raw();
    dut->reset = 0;
    uint64_t cyc = 0;
    while (cyc < max_cycles) {
        uint32_t pc = dut->imem_addr;
        dut->imem_rdata = (pc >> 2) < imem.size() ? imem[pc >> 2] : 0u;
        dut->eval();
        if (g_trace && cyc >= g_trace_start && cyc < g_trace_start + g_trace_n) {
            fprintf(stderr,
                    "TR %llu pc=%08x insn=%08x exv=%u dreq=%u drdy=%u dwen=%u da=%08x "
                    "dresp=%u rd=%u alu=%08x wb=%u rd=%u val=%08x\n",
                    (unsigned long long)cyc, pc, dut->imem_rdata,
                    (unsigned)dut->top_ex_valid,
                    (unsigned)dut->top_dmem_req_valid,
                    (unsigned)dut->top_dmem_req_ready,
                    (unsigned)dut->top_dmem_req_wen,
                    (unsigned)dut->top_dmem_req_addr,
                    (unsigned)dut->top_dmem_resp_valid,
                    (unsigned)dut->top_ex_rd,
                    (unsigned)dut->top_ex_alu_out,
                    (unsigned)dut->top_ex_wb_we,
                    (unsigned)dut->top_ex_wb_rd,
                    (unsigned)dut->top_ex_wb_val);
        }
        // Observe CPU dmem store requests (accepted when ready).
        if (dut->top_dmem_req_valid && dut->top_dmem_req_ready &&
            dut->top_dmem_req_wen) {
            uint32_t addr = dut->top_dmem_req_addr;
            if (addr == FW_MAGIC_ADDR && dut->top_dmem_req_wdata == FW_MAGIC_VAL) {
                res.magic_seen = true;
                res.cycles = cyc;
                // Let the store commit before the harness reads memory.
                tick_raw();
                tick_raw();
                return res;
            }
            if (addr == FW_CYCLE_START && !res.start_seen) {
                res.start_seen = true;
                res.start_cyc = cyc;
            }
            if (addr == FW_CYCLE_END && !res.end_seen) {
                res.end_seen = true;
                res.end_cyc = cyc;
            }
        }
        tick_raw();
        cyc++;
    }
    res.cycles = cyc;
    fprintf(stderr, "TIMEOUT pc=%08x cycles=%llu\n", (unsigned)dut->imem_addr,
            (unsigned long long)cyc);
    return res;
}

struct Args {
    std::string bin;
    std::string images;
    std::string out;
    std::string tag = "run";
    uint32_t nimages = 0;
    uint32_t start_batch = 0;
    uint32_t nbatches = 0;
    uint32_t latency = 1;
    uint64_t max_cycles = 50000000ULL;
    bool cycle_mode = false;
    std::string dump_mem;
};

static Args parse_args(int argc, char **argv) {
    Args a;
    for (int i = 1; i < argc; i++) {
        std::string k = argv[i];
        auto need = [&](const char *name) -> const char * {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for %s\n", name);
                exit(2);
            }
            return argv[++i];
        };
        if (k == "--bin")
            a.bin = need("--bin");
        else if (k == "--images")
            a.images = need("--images");
        else if (k == "--out")
            a.out = need("--out");
        else if (k == "--tag")
            a.tag = need("--tag");
        else if (k == "--nimages")
            a.nimages = (uint32_t)strtoul(need("--nimages"), nullptr, 0);
        else if (k == "--start-batch")
            a.start_batch = (uint32_t)strtoul(need("--start-batch"), nullptr, 0);
        else if (k == "--nbatches")
            a.nbatches = (uint32_t)strtoul(need("--nbatches"), nullptr, 0);
        else if (k == "--latency")
            a.latency = (uint32_t)strtoul(need("--latency"), nullptr, 0);
        else if (k == "--max-cycles")
            a.max_cycles = strtoull(need("--max-cycles"), nullptr, 0);
        else if (k == "--cycle-mode")
            a.cycle_mode = true;
        else if (k == "--dump-mem")
            a.dump_mem = need("--dump-mem");
        else if (k == "--trace") {
            g_trace = true;
            g_trace_n = strtoull(need("--trace"), nullptr, 0);
        }
        else if (k == "--trace-start")
            g_trace_start = strtoull(need("--trace-start"), nullptr, 0);
        else
            die("unknown argument");
    }
    if (a.bin.empty() || a.out.empty()) {
        die("--bin and --out are required");
    }
    if (!a.cycle_mode && a.images.empty()) {
        die("--images required unless --cycle-mode");
    }
    return a;
}

int main(int argc, char **argv) {
    Args args = parse_args(argc, argv);

    // Load firmware binary.
    FILE *fb = fopen(args.bin.c_str(), "rb");
    if (!fb) {
        die("cannot open firmware binary");
    }
    std::vector<uint8_t> bin;
    {
        uint8_t buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof buf, fb)) > 0) {
            bin.insert(bin.end(), buf, buf + n);
        }
    }
    fclose(fb);

    // Load images.
    std::vector<uint8_t> images;
    uint32_t nimages = 0;
    if (!args.cycle_mode) {
        FILE *fi = fopen(args.images.c_str(), "rb");
        if (!fi) {
            die("cannot open images file");
        }
        fseek(fi, 0, SEEK_END);
        long sz = ftell(fi);
        fseek(fi, 0, SEEK_SET);
        if (sz <= 0 || (sz % (long)FW_IMG_BYTES) != 0) {
            die("images file size not a multiple of 784 bytes");
        }
        nimages = (uint32_t)(sz / (long)FW_IMG_BYTES);
        if (args.nimages != 0 && args.nimages < nimages) {
            nimages = args.nimages;
        }
        images.resize((size_t)nimages * FW_IMG_BYTES);
        size_t got = fread(images.data(), 1, images.size(), fi);
        fclose(fi);
        if (got != images.size()) {
            die("short read on images file");
        }
    }

    dut = new Vtop;
    imem.assign(8192, 0);
    dut->clk = 0;
    dut->reset = 1;
    dut->mem_latency = (uint8_t)(args.latency > 255 ? 255 : args.latency);
    dut->tb_mem_we = 0;
    dut->tb_mem_waddr = 0;
    dut->tb_mem_wdata = 0;
    dut->tb_mem_raddr = 0;
    dut->imem_rdata = 0;
    dut->eval();
    tick_raw();
    load_program(bin);

    FILE *fo = fopen(args.out.c_str(), "w");
    if (!fo) {
        die("cannot open output file");
    }
    fprintf(fo, "TAG %s\n", args.tag.c_str());
    fprintf(fo, "LATENCY %u\n", args.latency);
    fprintf(fo, "NIMAGES %u\n", nimages);

    if (args.cycle_mode) {
        uint32_t img_words = (FW_BATCH * FW_IMG_BYTES + 3) / 4;
        (void)img_words;
        dut->reset = 1;
        tick_raw();
        dut->reset = 0;
        BatchResult br = run_batch(args.max_cycles);
        fprintf(fo, "CYCLE_RUN magic %d cycles %llu start_seen %d start_cyc %llu "
                    "end_seen %d end_cyc %llu store_span %llu\n",
                (int)br.magic_seen, (unsigned long long)br.cycles,
                (int)br.start_seen, (unsigned long long)br.start_cyc,
                (int)br.end_seen, (unsigned long long)br.end_cyc,
                (unsigned long long)(br.end_seen && br.start_seen && br.end_cyc >= br.start_cyc
                                         ? br.end_cyc - br.start_cyc
                                         : 0));
        for (uint32_t w = 0; w < 16; w++) {
            uint32_t v = mem_read_word(((FW_OUTPUT_BASE + 0x100u) >> 2) + w);
            fprintf(fo, "OUT %u %u\n", w, v);
        }
        fclose(fo);
        delete dut;
        return 0;
    }

    uint32_t nb_total = (nimages + FW_BATCH - 1) / FW_BATCH;
    uint32_t b0 = args.start_batch;
    uint32_t b1 = nb_total;
    if (args.nbatches != 0 && b0 + args.nbatches < b1) {
        b1 = b0 + args.nbatches;
    }
    if (b0 > b1) {
        b0 = b1;
    }

    for (uint32_t b = b0; b < b1; b++) {
        uint32_t img0 = b * FW_BATCH;
        uint32_t nimg = nimages - img0;
        if (nimg > FW_BATCH) {
            nimg = FW_BATCH;
        }
        // Hold reset while rewriting the input buffer in internal memory.
        dut->reset = 1;
        tick_raw();
        write_image_words(images.data(), nimg, img0);
        tick_raw();
        dut->reset = 0;
        BatchResult br = run_batch(args.max_cycles);

        uint32_t hdr[32];
        for (uint32_t w = 0; w < 32; w++) {
            hdr[w] = mem_read_word((FW_OUTPUT_BASE >> 2) + w);
        }
        unsigned int hdr_ui[32];
        for (uint32_t w = 0; w < 32; w++) {
            hdr_ui[w] = (unsigned int)hdr[w];
        }
        uint32_t fw_delta_lo = hdr_ui[2];
        uint32_t fw_delta_hi = hdr_ui[3];
        uint64_t fw_delta = ((uint64_t)fw_delta_hi << 32) | fw_delta_lo;
        // hdr[4..10] = aggregate perf counters; hdr[11..31] = per-FSM-state
        // cycle counters (ROCC_PERF_STATE_IDLE..ROCC_PERF_STATE_WRITE).
        fprintf(fo, "BATCH %u cycles %llu magic %d status %u fw_delta %llu "
                    "perf %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\n",
                b, (unsigned long long)br.cycles, (int)br.magic_seen,
                hdr_ui[1], (unsigned long long)fw_delta,
                hdr_ui[4], hdr_ui[5], hdr_ui[6], hdr_ui[7], hdr_ui[8], hdr_ui[9], hdr_ui[10],
                hdr_ui[11], hdr_ui[12], hdr_ui[13], hdr_ui[14], hdr_ui[15],
                hdr_ui[16], hdr_ui[17], hdr_ui[18], hdr_ui[19], hdr_ui[20], hdr_ui[21],
                hdr_ui[22], hdr_ui[23], hdr_ui[24], hdr_ui[25], hdr_ui[26], hdr_ui[27],
                hdr_ui[28], hdr_ui[29], hdr_ui[30], hdr_ui[31]);
        if (br.magic_seen && hdr[0] == FW_MAGIC_VAL) {
            for (uint32_t i = 0; i < nimg; i++) {
                uint32_t base_word = (FW_OUTPUT_BASE + 0x100u +
                                      i * 0x100u) >> 2;
                uint32_t words[0x40];
                for (uint32_t w = 0; w < 0x40; w++) {
                    words[w] = mem_read_word(base_word + w);
                }
                int32_t logits[10];
                for (int n = 0; n < 10; n++) {
                    logits[n] = (int32_t)words[n];
                }
                int32_t pred = (int32_t)words[10];
                uint8_t outs[10];
                for (int n = 0; n < 4; n++) {
                    outs[n] = (uint8_t)((words[11] >> (8 * n)) & 0xFFu);
                    outs[n + 4] = (uint8_t)((words[12] >> (8 * n)) & 0xFFu);
                }
                outs[8] = (uint8_t)(words[13] & 0xFFu);
                outs[9] = (uint8_t)((words[13] >> 8) & 0xFFu);
                uint8_t hidden[16];
                for (int n = 0; n < 16; n++) {
                    hidden[n] = (uint8_t)((words[15 + (n / 4)] >>
                                           (8 * (n % 4))) & 0xFFu);
                }
                fprintf(fo, "IMG %u pred %d logits", img0 + i, pred);
                for (int n = 0; n < 10; n++) {
                    fprintf(fo, " %d", logits[n]);
                }
                fprintf(fo, " outs");
                for (int n = 0; n < 10; n++) {
                    fprintf(fo, " %u", (unsigned)outs[n]);
                }
                fprintf(fo, " hidden");
                for (int n = 0; n < 16; n++) {
                    fprintf(fo, " %u", (unsigned)hidden[n]);
                }
                fprintf(fo, "\n");
            }
        } else {
            fprintf(fo, "ERROR batch %u magic_seen=%d header_magic=0x%08x\n",
                    b, (int)br.magic_seen, hdr[0]);
        }
    }
    fclose(fo);
    if (!args.dump_mem.empty()) {
        FILE *dm = fopen(args.dump_mem.c_str(), "wb");
        if (!dm) die("cannot open dump-mem file");
        for (uint32_t w = 0; w < 8192; w++) {
            uint32_t v = mem_read_word(w);
            fwrite(&v, 4, 1, dm);
        }
        fclose(dm);
    }
    delete dut;
    return 0;
}
