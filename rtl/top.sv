// top.sv — Integrated RoCC AI coprocessor system.
//
// Connects:
//   rv32im_core (host)  <-> unified memory  <-> top_accelerator
//
// Memory map (byte addresses, word-aligned):
//   0x0000 .. MEM_WORDS*4-1 : unified instruction/data image. The testbench
//     supplies instruction fetch (imem) and preloads this same image into the
//     internal data memory through the tb_mem_* initialization port.
//   Firmware chooses its own code/rodata/data/result layout inside that map.
//
// The host core issues RoCC custom-0 (opcode 0x0B) commands to the
// accelerator via rocc_cmd_*/rocc_resp_* ports. The accelerator DMA reads
// input/weight words from memory through its mem_* port.
//
// Synchronous active-high reset. Single clock.
module top #(
    parameter int XLEN      = 32,
    parameter int ARRAY_N   = 4,
    parameter int DATA_W    = 8,
    parameter int ACC_W     = 32,
    parameter int SPAD_DEPTH= 4096,
    parameter int MEM_WORDS = 8192   // word-addressable depth (32 KiB default)
) (
    input  logic clk,
    input  logic reset,
    input  logic [7:0] mem_latency,  // host/DMA memory latency in cycles (>=1)

    // ---------------- Testbench preload/read port (memory words) ----------------
    input  logic        tb_mem_we,
    input  logic [31:0] tb_mem_waddr,
    input  logic [31:0] tb_mem_wdata,
    input  logic [31:0] tb_mem_raddr,
    output logic [31:0] tb_mem_rdata,

    // ---------------- Instruction memory (testbench drives) ----------------
    output logic [XLEN-1:0] imem_addr,
    input  logic [XLEN-1:0] imem_rdata,

    // ---------------- Core dmem port observability ----------------
    output logic                   top_dmem_req_valid,
    output logic                   top_dmem_req_ready,
    output logic [XLEN-1:0]        top_dmem_req_addr,
    output logic                   top_dmem_req_wen,
    output logic [XLEN-1:0]        top_dmem_req_wdata,
    output logic                   top_dmem_resp_valid,
    output logic [XLEN-1:0]        top_dmem_resp_rdata,

    // ---------------- Accelerator DMA port observability ----------------
    output logic                   top_dma_req_valid,
    output logic                   top_dma_req_ready,
    output logic [31:0]            top_dma_req_addr,
    output logic                   top_dma_req_wen,
    output logic [31:0]            top_dma_req_wdata,
    output logic                   top_dma_resp_valid,
    output logic [31:0]            top_dma_resp_rdata,

    // ---------------- Core pc observability ----------------
    output logic [XLEN-1:0]        top_pc,

    // ---------------- Core pipeline observability ----------------
    output logic [XLEN-1:0]        top_ex_alu_out,
    output logic [4:0]             top_ex_rd,
    output logic                   top_ex_valid,
    output logic [4:0]             top_ex_rs1,
    output logic [4:0]             top_ex_rs2,
    output logic [XLEN-1:0]        top_ex_rs1_val,
    output logic [XLEN-1:0]        top_ex_rs2_val,
    output logic [XLEN-1:0]        top_alu_a,
    output logic [XLEN-1:0]        top_alu_b,
    output logic [XLEN-1:0]        top_alu_sum,
    output logic                   top_mem_rd_we,
    output logic [4:0]             top_mem_rd_addr,
    output logic [XLEN-1:0]        top_mem_rd_val,
    output logic                   top_ex_wb_we,
    output logic [4:0]             top_ex_wb_rd,
    output logic [XLEN-1:0]        top_ex_wb_val,
    output logic [6:0]             top_ex_opcode,
    output logic [31:0]            top_id_instr,
    output logic [31:0]            top_ex_instr,
    output logic [XLEN-1:0]        top_mem0,
    output logic                   top_accel_busy
);

    localparam int MEM_ADDR_W = $clog2(MEM_WORDS);

    // ---------------- Core <-> memory ----------------
    logic [XLEN-1:0] dmem_req_addr;
    logic            dmem_req_wen;
    logic [XLEN-1:0] dmem_req_wdata;
    logic [1:0]      dmem_req_size;
    logic            dmem_req_valid;
    logic            dmem_req_ready;
    logic            dmem_resp_valid;
    logic [XLEN-1:0] dmem_resp_rdata;

    // ---------------- Accelerator <-> memory (DMA) ----------------
    logic            dma_req_valid;
    logic            dma_req_ready;
    logic [31:0]     dma_req_addr;
    logic            dma_req_wen;
    logic [31:0]     dma_req_wdata;
    logic            dma_resp_valid;
    logic [31:0]     dma_resp_rdata;

    // ---------------- RoCC (core <-> accelerator) ----------------
    logic                   rocc_cmd_valid;
    logic                   rocc_cmd_ready;
    logic [6:0]             rocc_cmd_funct7;
    logic                   rocc_cmd_xd;
    logic                   rocc_cmd_xs1;
    logic                   rocc_cmd_xs2;
    logic [XLEN-1:0]        rocc_cmd_rs1;
    logic [XLEN-1:0]        rocc_cmd_rs2;
    logic [4:0]             rocc_cmd_rd;
    logic                   rocc_resp_valid;
    logic                   rocc_resp_ready;
    logic [4:0]             rocc_resp_rd;
    logic [XLEN-1:0]        rocc_resp_data;

    // ---------------- Unified data memory (preloaded by testbench) ----------------
    logic [XLEN-1:0] mem [0:MEM_WORDS-1];

    always_ff @(posedge clk) begin
        if (tb_mem_we && (tb_mem_waddr < MEM_WORDS))
            mem[tb_mem_waddr[MEM_ADDR_W-1:0]] <= tb_mem_wdata;
    end
    always_comb begin
        if (tb_mem_raddr < MEM_WORDS)
            tb_mem_rdata = mem[tb_mem_raddr[MEM_ADDR_W-1:0]];
        else
            tb_mem_rdata = 32'd0;
    end

    // Dmem: byte-addressable load/store, configurable latency (mem_latency >= 1).
    // Load response returns the requested bytes in the low bits (the core
    // performs LB/LH/LBU/LHU sign/zero extension); stores merge only the
    // addressed bytes (SB/SH/SW), matching the RV32IM reference model.
    logic dmem_pending;
    logic [7:0] dmem_wait;
    logic [MEM_ADDR_W+1:2] dmem_addr_reg;
    logic [1:0]            dmem_byte_addr_reg;
    logic [1:0]            dmem_size_reg;
    logic [31:0]           dmem_word_rd;
    logic [31:0]           dmem_load_val;
    logic [31:0]           dmem_store_mask;
    logic [31:0]           dmem_store_val;

    always_comb begin
        dmem_word_rd = mem[dmem_addr_reg];
        unique case (dmem_size_reg)
            2'd0: dmem_load_val = (dmem_word_rd >> (8 * dmem_byte_addr_reg)) & 32'h0000_00FF;
            2'd1: dmem_load_val = (dmem_word_rd >> (8 * dmem_byte_addr_reg)) & 32'h0000_FFFF;
            default: dmem_load_val = dmem_word_rd;
        endcase
        unique case (dmem_req_size)
            2'd0: dmem_store_mask = 32'h0000_00FF << (8 * dmem_req_addr[1:0]);
            2'd1: dmem_store_mask = 32'h0000_FFFF << (16 * dmem_req_addr[1]);
            default: dmem_store_mask = 32'hFFFF_FFFF;
        endcase
        dmem_store_val = (mem[dmem_req_addr[MEM_ADDR_W+1:2]] & ~dmem_store_mask) |
                         ((dmem_req_wdata << (8 * dmem_req_addr[1:0])) & dmem_store_mask);
    end

    always_ff @(posedge clk) begin
        if (reset) begin
            dmem_pending    <= 1'b0;
            dmem_wait       <= 8'd0;
            dmem_resp_valid <= 1'b0;
            dmem_resp_rdata <= '0;
        end else begin
            dmem_resp_valid <= 1'b0;
            if (dmem_pending) begin
                if (dmem_wait > 8'd1) begin
                    dmem_wait <= dmem_wait - 8'd1;
                end else begin
                    dmem_resp_valid <= 1'b1;
                    dmem_resp_rdata <= dmem_load_val;
                    dmem_pending <= 1'b0;
                end
            end
            if (dmem_req_valid && !dmem_pending) begin
                if (dmem_req_wen) begin
                    // Stores commit at handshake and do not occupy the read pipeline.
                    mem[dmem_req_addr[MEM_ADDR_W+1:2]] <= dmem_store_val;
                end else begin
                    dmem_pending       <= 1'b1;
                    dmem_wait          <= (mem_latency == 8'd0) ? 8'd1 : mem_latency;
                    dmem_addr_reg      <= dmem_req_addr[MEM_ADDR_W+1:2];
                    dmem_byte_addr_reg <= dmem_req_addr[1:0];
                    dmem_size_reg      <= dmem_req_size;
                end
            end
        end
    end
    assign dmem_req_ready = !dmem_pending;

    // Accelerator DMA mem port: read-only, configurable latency.
    logic dma_pending;
    logic [7:0] dma_wait;
    logic [MEM_ADDR_W+1:2] dma_addr_reg;
    always_ff @(posedge clk) begin
        if (reset) begin
            dma_pending     <= 1'b0;
            dma_wait        <= 8'd0;
            dma_resp_valid  <= 1'b0;
            dma_resp_rdata  <= '0;
        end else begin
            dma_resp_valid <= 1'b0;
            if (dma_pending) begin
                if (dma_wait > 8'd1) begin
                    dma_wait <= dma_wait - 8'd1;
                end else begin
                    dma_resp_valid <= 1'b1;
                    dma_resp_rdata <= mem[dma_addr_reg];
                    dma_pending <= 1'b0;
                end
            end
            if (dma_req_valid && !dma_pending && !dmem_pending && !dma_req_wen) begin
                dma_pending <= 1'b1;
                dma_wait    <= (mem_latency == 8'd0) ? 8'd1 : mem_latency;
                dma_addr_reg <= dma_req_addr[MEM_ADDR_W+1:2];
            end
        end
    end
    assign dma_req_ready = !dma_pending && !dmem_pending;

    // imem always ready (combinational)
    logic imem_ready_int;
    assign imem_ready_int = 1'b1;

    // ---------------- Host core ----------------
    logic [XLEN-1:0] core_pc;
    rv32im_core #(.XLEN(XLEN)) core_inst (
        .clk(clk), .reset(reset),
        .imem_addr(imem_addr), .imem_rdata(imem_rdata), .imem_ready(imem_ready_int),
        .dmem_req_valid(dmem_req_valid), .dmem_req_ready(dmem_req_ready),
        .dmem_req_addr(dmem_req_addr), .dmem_req_wen(dmem_req_wen),
        .dmem_req_wdata(dmem_req_wdata), .dmem_req_size(dmem_req_size),
        .dmem_resp_valid(dmem_resp_valid), .dmem_resp_rdata(dmem_resp_rdata),
        .rocc_cmd_valid(rocc_cmd_valid), .rocc_cmd_ready(rocc_cmd_ready),
        .rocc_cmd_funct7(rocc_cmd_funct7), .rocc_cmd_xd(rocc_cmd_xd),
        .rocc_cmd_xs1(rocc_cmd_xs1), .rocc_cmd_xs2(rocc_cmd_xs2),
        .rocc_cmd_rs1(rocc_cmd_rs1), .rocc_cmd_rs2(rocc_cmd_rs2),
        .rocc_cmd_rd(rocc_cmd_rd),
        .rocc_resp_valid(rocc_resp_valid), .rocc_resp_ready(rocc_resp_ready),
        .rocc_resp_rd(rocc_resp_rd), .rocc_resp_data(rocc_resp_data),
        .pc(core_pc),
        .top_ex_alu_out(top_ex_alu_out), .top_ex_rd(top_ex_rd),
        .top_ex_valid(top_ex_valid), .top_mem_rd_we(top_mem_rd_we),
        .top_mem_rd_addr(top_mem_rd_addr), .top_mem_rd_val(top_mem_rd_val),
        .top_ex_wb_we(top_ex_wb_we), .top_ex_wb_rd(top_ex_wb_rd),
        .top_ex_wb_val(top_ex_wb_val),
        .top_ex_opcode(top_ex_opcode), .top_id_instr(top_id_instr),
        .top_ex_instr(top_ex_instr),
        .top_ex_rs1(top_ex_rs1), .top_ex_rs2(top_ex_rs2),
        .top_ex_rs1_val(top_ex_rs1_val), .top_ex_rs2_val(top_ex_rs2_val),
        .top_alu_a(top_alu_a), .top_alu_b(top_alu_b), .top_alu_sum(top_alu_sum)
    );
    assign top_pc = core_pc;

    // expose core dmem port for testbench observability
    assign top_dmem_req_valid = dmem_req_valid;
    assign top_dmem_req_ready = dmem_req_ready;
    assign top_dmem_req_addr  = dmem_req_addr;
    assign top_dmem_req_wen   = dmem_req_wen;
    assign top_dmem_req_wdata = dmem_req_wdata;
    assign top_dmem_resp_valid = dmem_resp_valid;
    assign top_dmem_resp_rdata = dmem_resp_rdata;

    // expose accelerator dma port for testbench observability
    assign top_dma_req_valid  = dma_req_valid;
    assign top_dma_req_ready  = dma_req_ready;
    assign top_dma_req_addr   = dma_req_addr;
    assign top_dma_req_wen    = dma_req_wen;
    assign top_dma_req_wdata  = dma_req_wdata;
    assign top_dma_resp_valid = dma_resp_valid;
    assign top_dma_resp_rdata = dma_resp_rdata;

    // ---------------- Accelerator ----------------
    top_accelerator #(.ARRAY_N(ARRAY_N), .DATA_W(DATA_W), .ACC_W(ACC_W),
                      .SPAD_DEPTH(SPAD_DEPTH), .XLEN(XLEN)) accel_inst (
        .clk(clk), .reset(reset),
        .rocc_cmd_valid(rocc_cmd_valid), .rocc_cmd_ready(rocc_cmd_ready),
        .rocc_cmd_funct7(rocc_cmd_funct7), .rocc_cmd_xd(rocc_cmd_xd),
        .rocc_cmd_xs1(rocc_cmd_xs1), .rocc_cmd_xs2(rocc_cmd_xs2),
        .rocc_cmd_rs1(rocc_cmd_rs1), .rocc_cmd_rs2(rocc_cmd_rs2),
        .rocc_cmd_rd(rocc_cmd_rd),
        .rocc_resp_valid(rocc_resp_valid), .rocc_resp_ready(rocc_resp_ready),
        .rocc_resp_rd(rocc_resp_rd), .rocc_resp_data(rocc_resp_data),
        .rocc_busy(top_accel_busy),
        .mem_req_valid(dma_req_valid), .mem_req_ready(dma_req_ready),
        .mem_req_addr(dma_req_addr), .mem_req_wen(dma_req_wen),
        .mem_req_wdata(dma_req_wdata),
        .mem_resp_valid(dma_resp_valid), .mem_resp_rdata(dma_resp_rdata)
    );

    // consume unused upper address bits
    logic _unused;
    assign _unused = ^{imem_addr[31:MEM_ADDR_W+2], imem_addr[1:0],
                       core_pc};

    // expose mem[0] for testbench verification
    assign top_mem0 = mem[0];
endmodule
