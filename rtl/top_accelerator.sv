// top_accelerator.sv — RoCC INT8 AI coprocessor top (custom-0 opcode 0x0B).
//
// Host interface (RoCC-style):
//   cmd  : host -> accel (command + operands)
//   resp : accel -> host (response data + rd), handshaked with resp_ready
//   mem  : DMA read port to host memory (word-aligned, one outstanding read)
//
// Commands (funct7): CFG=0x00, LD_W=0x01, LD_A=0x02, EXEC=0x03, READ=0x04,
//                   BIAS_WR=0x05, PERF_RD=0x06
// funct3 = {xd, xs1, xs2} operand-valid flags (validated per command).
//
// INT8 packing: four int8 elements per 32-bit word, little-endian byte lanes.
//   Activation row/vector: ceil(K/4) words, element k in word k/4 lane k%4.
//   Weight row (one output column) n: ceil(K/4) words, row-major over n.
//   Output columns: ceil(N/4) words, element n in word n/4 lane n%4.
//
// Scratchpad default depth is 4096 words (16 KiB) so the full 784->16->10
// packed weights (3136 + 40 words) plus a 4-image batch fit resident.
//
// Single clock, synchronous active-high reset, no CDC.
module top_accelerator #(
    parameter int ARRAY_N  = 4,
    parameter int DATA_W   = 8,
    parameter int ACC_W    = 32,
    parameter int SPAD_DEPTH = 4096,
    parameter int XLEN     = 32
) (
    input  logic                   clk,
    input  logic                   reset,

    // ---------------- RoCC command (host -> accel) ----------------
    // Rocket RoCCIO-style: funct7 selects command; xd/xs1/xs2 are separate
    // operand-valid flags (not packed into funct3).
    input  logic                   rocc_cmd_valid,
    output logic                   rocc_cmd_ready,
    input  logic [6:0]             rocc_cmd_funct7,
    input  logic                   rocc_cmd_xd,
    input  logic                   rocc_cmd_xs1,
    input  logic                   rocc_cmd_xs2,
    input  logic [XLEN-1:0]        rocc_cmd_rs1,
    input  logic [XLEN-1:0]        rocc_cmd_rs2,
    input  logic [4:0]             rocc_cmd_rd,

    // ---------------- RoCC response (accel -> host) ----------------
    output logic                   rocc_resp_valid,
    input  logic                   rocc_resp_ready,
    output logic [4:0]             rocc_resp_rd,
    output logic [XLEN-1:0]        rocc_resp_data,

    // ---------------- Accelerator busy ----------------
    output logic                   rocc_busy,

    // ---------------- DMA memory port ----------------
    output logic                   mem_req_valid,
    input  logic                   mem_req_ready,
    output logic [31:0]            mem_req_addr,
    output logic                   mem_req_wen,
    output logic [31:0]            mem_req_wdata,
    input  logic                   mem_resp_valid,
    input  logic [31:0]            mem_resp_rdata
);

    localparam int SPAD_ADDR_W = $clog2(SPAD_DEPTH);
    localparam int MAX_COLS    = 16;

    // This implementation packs four int8 lanes per 32-bit word and executes
    // ARRAY_N=4 columns per output group. Guard unsupported elaboration.
    initial begin
        if (ARRAY_N != 4)
            $error("top_accelerator: this build supports ARRAY_N=4");
        if (DATA_W != 8 || ACC_W != 32)
            $error("top_accelerator: this build supports DATA_W=8, ACC_W=32");
        if (SPAD_ADDR_W > 16)
            $error("top_accelerator: SPAD_ADDR_W exceeds 16-bit command fields");
    end

    // ---------------- Command decode ----------------
    localparam logic [6:0] CMD_CFG     = 7'h00;
    localparam logic [6:0] CMD_LD_W    = 7'h01;
    localparam logic [6:0] CMD_LD_A    = 7'h02;
    localparam logic [6:0] CMD_EXEC    = 7'h03;
    localparam logic [6:0] CMD_READ    = 7'h04;
    localparam logic [6:0] CMD_BIAS_WR = 7'h05;
    localparam logic [6:0] CMD_PERF_RD = 7'h06;

    logic funct7_ok, funct3_ok;
    logic xd, xs1, xs2;
    assign xd = rocc_cmd_xd;
    assign xs1 = rocc_cmd_xs1;
    assign xs2 = rocc_cmd_xs2;
    assign funct7_ok = (rocc_cmd_funct7 <= CMD_PERF_RD);

    always_comb begin
        unique case (rocc_cmd_funct7)
            CMD_CFG:     funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
            CMD_LD_W:    funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
            CMD_LD_A:    funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
            CMD_EXEC:    funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
            CMD_READ:    funct3_ok = (xd == 1'b1 && xs1 == 1'b1 && xs2 == 1'b0);
            CMD_BIAS_WR: funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
            CMD_PERF_RD: funct3_ok = (xd == 1'b1 && xs1 == 1'b1 && xs2 == 1'b0);
            default:     funct3_ok = 1'b0;
        endcase
    end

    // ---------------- Config registers ----------------
    // 0 input_base (unused by current EXEC; kept for software/readback)
    // 1 weight_base, 2 output_base: software bookkeeping
    // 3 K, 4 N, 5 active post-process shift (layers load this before EXEC),
    // 6 alternate shift slot, 7..10 software/reserved, 11..14 reserved read 0,
    // 15 status/clear error flag.
    logic [XLEN-1:0] cfg_reg [0:15];

    // ---------------- Per-column bias / outputs ----------------
    logic signed [ACC_W-1:0] bias_reg [0:MAX_COLS-1];
    logic signed [DATA_W-1:0] out_buf [0:MAX_COLS-1];
    logic signed [ACC_W-1:0] raw_buf [0:MAX_COLS-1];

    // ---------------- Sticky error flag / perf counters ----------------
    logic error_flag;
    logic [31:0] total_busy_cycles, dma_cycles, mac_cycles;
    logic [31:0] stall_cycles, commands_retired, dma_words_moved;
    // Per-FSM-state cycle counters (index 0..13, see state_idx()).
    logic [31:0] state_cycles [0:13];

    function automatic logic [31:0] sat_inc(input logic [31:0] v);
        sat_inc = (v == 32'hFFFF_FFFF) ? v : (v + 32'd1);
    endfunction

    // ---------------- Response registers ----------------
    logic [4:0]       resp_rd_reg;
    logic [XLEN-1:0]  resp_data_reg;

    // ---------------- FSM state ----------------
    typedef enum logic [3:0] {
        ST_IDLE, ST_RESP,
        ST_LD_RUN, ST_LD_WAIT,
        ST_EX_CLEAR, ST_EX_RD_IN, ST_EX_CAP_IN,
        ST_EX_RD_W, ST_EX_CAP_W,
        ST_EX_MAC_LOAD, ST_EX_MAC_RUN, ST_EX_NEXT,
        ST_EX_PP, ST_EX_WRITE
    } state_t;
    state_t state;

    // FSM state -> counter index map (must come after state_t typedef).
    function automatic logic [3:0] state_idx(input state_t s);
        unique case (s)
            ST_IDLE:       state_idx = 4'd0;
            ST_RESP:       state_idx = 4'd1;
            ST_LD_RUN:     state_idx = 4'd2;
            ST_LD_WAIT:    state_idx = 4'd3;
            ST_EX_CLEAR:   state_idx = 4'd4;
            ST_EX_RD_IN:   state_idx = 4'd5;
            ST_EX_CAP_IN:  state_idx = 4'd6;
            ST_EX_RD_W:    state_idx = 4'd7;
            ST_EX_CAP_W:   state_idx = 4'd8;
            ST_EX_MAC_LOAD:state_idx = 4'd9;
            ST_EX_MAC_RUN: state_idx = 4'd10;
            ST_EX_NEXT:    state_idx = 4'd11;
            ST_EX_PP:      state_idx = 4'd12;
            ST_EX_WRITE:   state_idx = 4'd13;
            default:       state_idx = 4'd0;
        endcase
    endfunction

    logic [3:0] cur_state_idx;

    // ---------------- Captured command / state ----------------
    logic [4:0]       rocc_cmd_rd_r;
    logic [15:0]      dma_rem;
    logic [15:0]      dma_spad_addr;
    logic [31:0]      dma_mem_addr;
    logic [SPAD_ADDR_W-1:0] ex_in_r, ex_w_r, ex_out_r;
    logic [31:0]      ex_k_r, ex_n_r, ex_wpr_r;
    logic [2:0]       ex_ng_r;
    logic [2:0]       ex_group;
    logic [1:0]       ex_wcol;
    logic [31:0]      ex_ktile;
    logic [31:0]      act_word;
    logic [31:0]      w_word [0:3];
    logic [2:0]       pp_col;
    logic [1:0]       cap_col;
    logic             pending_pp;

    // ---------------- Validation / decode combinational ----------------
    logic cmd_base_ok, cmd_range_ok, cmd_ok, cmd_accept, cmd_reject;
    logic [31:0] kcfg, ncfg, wpr_c, ng32;
    logic [63:0] in_end, w_end, out_end, w_words_c;
    logic [2:0]  ng_c;
    logic [31:0] ld_len_c, ld_dst_c, ex_waddr_c, ex_oaddr_c;
    logic [31:0] ld_dst_end_c;

    always_comb begin
        kcfg     = cfg_reg[3];
        ncfg     = cfg_reg[4];
        wpr_c    = (kcfg + 32'd3) >> 2;
        ng32     = (ncfg + 32'd3) >> 2;
        ng_c     = ng32[2:0];
        ld_len_c = {16'd0, rocc_cmd_rs2[31:16]};
        ld_dst_c = {16'd0, rocc_cmd_rs2[15:0]};
        ld_dst_end_c = ld_dst_c + ld_len_c;
        ex_waddr_c = {16'd0, rocc_cmd_rs2[31:16]};
        ex_oaddr_c = {16'd0, rocc_cmd_rs2[15:0]};
        w_words_c = {32'd0, ncfg} * {32'd0, wpr_c};
        in_end    = {32'd0, rocc_cmd_rs1} + {32'd0, wpr_c};
        w_end     = {32'd0, ex_waddr_c} + w_words_c;
        out_end   = {32'd0, ex_oaddr_c} + {32'd0, ng32};
        cmd_base_ok  = funct7_ok && funct3_ok;
        cmd_range_ok = 1'b0;

        unique case (rocc_cmd_funct7)
            CMD_CFG: begin
                cmd_range_ok = (rocc_cmd_rs1 < 32'd16);
            end
            CMD_LD_W, CMD_LD_A: begin
                if (ld_len_c == 32'd0) begin
                    cmd_range_ok = 1'b1;  // zero-length DMA is a safe no-op
                end else if (rocc_cmd_rs1[1:0] != 2'b00) begin
                    cmd_range_ok = 1'b0;  // memory address must be word-aligned
                end else if ((ld_dst_c < SPAD_DEPTH) && (ld_len_c <= SPAD_DEPTH) &&
                             (ld_dst_end_c <= SPAD_DEPTH)) begin
                    cmd_range_ok = 1'b1;
                end else begin
                    cmd_range_ok = 1'b0;
                end
            end
            CMD_EXEC: begin
                if (kcfg == 32'd0 || ncfg == 32'd0) begin
                    // k_len==0 / N==0 defined safe no-op
                    cmd_range_ok = 1'b1;
                end else if (kcfg > (SPAD_DEPTH * 4) || ncfg > MAX_COLS) begin
                    cmd_range_ok = 1'b0;
                end else begin
                    cmd_range_ok = (rocc_cmd_rs1 < SPAD_DEPTH) &&
                                   (ex_waddr_c < SPAD_DEPTH) &&
                                   (ex_oaddr_c < SPAD_DEPTH) &&
                                   (in_end   <= 64'(SPAD_DEPTH)) &&
                                   (w_end    <= 64'(SPAD_DEPTH)) &&
                                   (out_end  <= 64'(SPAD_DEPTH));
                end
            end
            CMD_READ: begin
                cmd_range_ok = (rocc_cmd_rs1[31:5] == 27'd0) &&
                               (ncfg != 32'd0) && (ncfg <= MAX_COLS) &&
                               ({28'd0, rocc_cmd_rs1[3:0]} < ncfg);
            end
            CMD_BIAS_WR: begin
                cmd_range_ok = (rocc_cmd_rs1 < MAX_COLS);
            end
            CMD_PERF_RD: begin
                // Selectors 0-6 aggregate counters; 7-20 per-FSM-state counters.
                cmd_range_ok = (rocc_cmd_rs1 <= 32'd20);
            end
            default: cmd_range_ok = 1'b0;
        endcase

        cmd_ok     = cmd_base_ok && cmd_range_ok;
        cmd_accept = rocc_cmd_valid && rocc_cmd_ready;
        cmd_reject = cmd_accept && !cmd_ok;
    end

    // ---------------- MAC array + post_process wiring ----------------
    logic                      mac_en, mac_clear_acc, mac_w_load;
    logic signed [ARRAY_N*DATA_W-1:0]  mac_a_in;
    logic signed [ARRAY_N*ARRAY_N*DATA_W-1:0] mac_w;
    logic signed [ARRAY_N*ACC_W-1:0]   mac_acc_out;
    logic                      mac_ovf;

    logic signed [ACC_W-1:0]   pp_acc_c;
    logic signed [ACC_W-1:0]   pp_bias_c;
    logic [DATA_W-1:0]         pp_shift_c;
    logic                      pp_en;
    logic signed [DATA_W-1:0]  pp_out;
    logic                      pp_sat;
    logic signed [ACC_W-1:0]   raw_sum_c;
    logic [2:0]                pp_col_cur;

    // ---------------- Scratchpad ----------------
    logic                      spad_we;
    logic [SPAD_ADDR_W-1:0]    spad_addr;
    logic signed [31:0]        spad_wdata;
    logic signed [31:0]        spad_rdata;

    scratchpad #(.SPAD_DEPTH(SPAD_DEPTH), .DATA_W(32)) spad_inst (
        .clk(clk), .reset(reset),
        .we(spad_we), .addr(spad_addr), .wdata(spad_wdata), .rdata(spad_rdata)
    );

    mac_array #(.ARRAY_N(ARRAY_N), .DATA_W(DATA_W), .ACC_W(ACC_W)) mac_inst (
        .clk(clk), .reset(reset),
        .en(mac_en), .clear_acc(mac_clear_acc),
        .a_in(mac_a_in), .w(mac_w), .w_load(mac_w_load),
        .acc_out(mac_acc_out), .ovf(mac_ovf)
    );

    post_process #(.DATA_W(DATA_W), .ACC_W(ACC_W)) pp_inst (
        .clk(clk), .reset(reset),
        .en(pp_en), .acc(pp_acc_c), .bias(pp_bias_c), .shift(pp_shift_c),
        .out(pp_out), .sat(pp_sat)
    );

    // ---------------- Datapath combinational ----------------
    logic [3:0] out_col_c;
    logic [63:0] w_addr_wide;
    logic [SPAD_ADDR_W-1:0] w_addr_next;
    logic [31:0] ex_wpr_inc;
    logic [31:0] out_word_c;

    always_comb begin
        out_col_c = {ex_group[1:0], ex_wcol};               // group*4 + wcol
        w_addr_wide = {{(64-SPAD_ADDR_W){1'b0}}, ex_w_r} +
                      ({60'd0, out_col_c} * {32'd0, ex_wpr_r}) +
                      {32'd0, ex_ktile};
        // Address for the next weight word (col+1) of the current ktile;
        // used to pipeline reads: issue word i+1 while capturing word i.
        w_addr_next = w_addr_wide[SPAD_ADDR_W-1:0] + ex_wpr_r[SPAD_ADDR_W-1:0];
        ex_wpr_inc = ex_ktile + 32'd1;
    end

    // Scratchpad read/write mux and MAC/post-process control
    always_comb begin
        spad_we    = 1'b0;
        spad_addr  = '0;
        spad_wdata = '0;
        mac_en        = 1'b0;
        mac_clear_acc = 1'b0;
        mac_w_load    = 1'b0;
        mac_w         = '0;
        mac_a_in      = '0;
        pp_en         = 1'b0;
        pp_acc_c      = '0;
        pp_bias_c     = '0;
        pp_shift_c    = cfg_reg[5][DATA_W-1:0];
        raw_sum_c     = '0;
        pp_col_cur    = pp_col;
        out_word_c    = 32'd0;
        for (int b = 0; b < 4; b++) begin
            if (({29'd0, ex_group} + b) < ex_n_r)
                out_word_c[b*8 +: 8] = out_buf[{ex_group[1:0], b[1:0]}][7:0];
        end

        unique case (state)
            ST_LD_WAIT: begin
                if (mem_resp_valid) begin
                    spad_we    = 1'b1;
                    spad_addr  = dma_spad_addr[SPAD_ADDR_W-1:0];
                    spad_wdata = $signed(mem_resp_rdata);
                end
            end
            ST_EX_CLEAR: begin
                mac_clear_acc = 1'b1;
            end
            ST_EX_RD_IN: begin
                spad_addr = ex_in_r + ex_ktile[SPAD_ADDR_W-1:0];
            end
            ST_EX_CAP_IN: begin
                // Capture the activation word; issue the first weight
                // word address (col 0) in the same cycle.
                spad_addr = w_addr_wide[SPAD_ADDR_W-1:0];
            end
            ST_EX_CAP_W: begin
                if (ex_wcol != 2'd3)
                    spad_addr = w_addr_next[SPAD_ADDR_W-1:0];
            end
            ST_EX_MAC_LOAD: begin
                mac_w_load = 1'b1;
                // Pack w_word[c] lane r into PE[r][c] flat row-major layout
                mac_w[0*DATA_W +: DATA_W] = w_word[0][7:0];
                mac_w[1*DATA_W +: DATA_W] = w_word[1][7:0];
                mac_w[2*DATA_W +: DATA_W] = w_word[2][7:0];
                mac_w[3*DATA_W +: DATA_W] = w_word[3][7:0];
                mac_w[4*DATA_W +: DATA_W] = w_word[0][15:8];
                mac_w[5*DATA_W +: DATA_W] = w_word[1][15:8];
                mac_w[6*DATA_W +: DATA_W] = w_word[2][15:8];
                mac_w[7*DATA_W +: DATA_W] = w_word[3][15:8];
                mac_w[8*DATA_W +: DATA_W] = w_word[0][23:16];
                mac_w[9*DATA_W +: DATA_W] = w_word[1][23:16];
                mac_w[10*DATA_W +: DATA_W] = w_word[2][23:16];
                mac_w[11*DATA_W +: DATA_W] = w_word[3][23:16];
                mac_w[12*DATA_W +: DATA_W] = w_word[0][31:24];
                mac_w[13*DATA_W +: DATA_W] = w_word[1][31:24];
                mac_w[14*DATA_W +: DATA_W] = w_word[2][31:24];
                mac_w[15*DATA_W +: DATA_W] = w_word[3][31:24];
            end
            ST_EX_MAC_RUN: begin
                mac_en = 1'b1;
                // activation lane r valid only if ktile*4+r < K
                for (int r = 0; r < 4; r++) begin
                    if (((ex_ktile << 2) + r) < ex_k_r)
                        mac_a_in[r*DATA_W +: DATA_W] = act_word[r*DATA_W +: DATA_W];
                    else
                        mac_a_in[r*DATA_W +: DATA_W] = '0;
                end
            end
            ST_EX_PP: begin
                if (pp_col < 3'd4) begin
                    pp_en      = 1'b1;
                    pp_acc_c   = mac_acc_out[pp_col[1:0]*ACC_W +: ACC_W];
                    pp_bias_c  = bias_reg[{ex_group[1:0], pp_col[1:0]}];
                    pp_shift_c = cfg_reg[5][DATA_W-1:0];
                    raw_sum_c  = mac_acc_out[pp_col[1:0]*ACC_W +: ACC_W] +
                                 bias_reg[{ex_group[1:0], pp_col[1:0]}];
                end
            end
            ST_EX_WRITE: begin
                spad_we   = 1'b1;
                spad_addr = ex_out_r + {{(SPAD_ADDR_W-3){1'b0}}, ex_group};
                spad_wdata = $signed(out_word_c);
            end
            default: ;
        endcase
    end

    // ---------------- DMA request outputs ----------------
    assign mem_req_valid = (state == ST_LD_RUN) && (dma_rem != 16'd0);
    assign mem_req_addr  = dma_mem_addr;
    assign mem_req_wen   = 1'b0;
    assign mem_req_wdata = 32'd0;

    // ---------------- Response outputs ----------------
    assign rocc_resp_valid = (state == ST_RESP);
    assign rocc_resp_rd    = resp_rd_reg;
    assign rocc_resp_data  = resp_data_reg;

    // ---------------- Command accept / FSM / datapath sequential ----------------
    always_ff @(posedge clk) begin
        if (reset) begin
            state           <= ST_IDLE;
            rocc_cmd_rd_r        <= 5'd0;
            resp_rd_reg     <= 5'd0;
            resp_data_reg   <= '0;
            dma_rem         <= 16'd0;
            dma_spad_addr   <= 16'd0;
            dma_mem_addr    <= 32'd0;
            ex_in_r         <= '0;
            ex_w_r          <= '0;
            ex_out_r        <= '0;
            ex_k_r          <= 32'd0;
            ex_n_r          <= 32'd0;
            ex_wpr_r        <= 32'd0;
            ex_ng_r         <= 3'd0;
            ex_group        <= 3'd0;
            ex_wcol         <= 2'd0;
            ex_ktile        <= 32'd0;
            act_word        <= 32'd0;
            for (int wi = 0; wi < 4; wi++) w_word[wi] <= 32'd0;
            pp_col          <= 3'd0;
            cap_col         <= 2'd0;
            pending_pp      <= 1'b0;
            for (int ci = 0; ci < 16; ci++) cfg_reg[ci] <= '0;
            for (int bi = 0; bi < MAX_COLS; bi++) begin
                bias_reg[bi] <= '0;
                out_buf[bi]  <= '0;
                raw_buf[bi]  <= '0;
            end
            total_busy_cycles <= 32'd0;
            dma_cycles        <= 32'd0;
            mac_cycles        <= 32'd0;
            stall_cycles      <= 32'd0;
            commands_retired  <= 32'd0;
            dma_words_moved   <= 32'd0;
            for (int si = 0; si < 14; si++)
                state_cycles[si] <= 32'd0;
        end else begin
            // Performance counters (hardware, independent of host mcycle)
            // Count every state once per cycle (includes IDLE for full breakdown).
            state_cycles[cur_state_idx] <= sat_inc(state_cycles[cur_state_idx]);
            if (state != ST_IDLE)
                total_busy_cycles <= sat_inc(total_busy_cycles);
            if (state == ST_LD_RUN || state == ST_LD_WAIT)
                dma_cycles <= sat_inc(dma_cycles);
            if (state == ST_EX_MAC_RUN)
                mac_cycles <= sat_inc(mac_cycles);
            if ((mem_req_valid && !mem_req_ready) || (rocc_resp_valid && !rocc_resp_ready))
                stall_cycles <= sat_inc(stall_cycles);
            if (state == ST_RESP && rocc_resp_ready)
                commands_retired <= sat_inc(commands_retired);
            if (state == ST_LD_WAIT && mem_resp_valid)
                dma_words_moved <= sat_inc(dma_words_moved);

            unique case (state)
                ST_IDLE: begin
                    if (cmd_accept && cmd_ok) begin
                        rocc_cmd_rd_r    <= rocc_cmd_rd;
                        resp_rd_reg <= rocc_cmd_rd;
                        resp_data_reg <= 32'd0;
                        unique case (rocc_cmd_funct7)
                            CMD_CFG: begin
                                if (rocc_cmd_rs1 <= 32'd10)
                                    resp_data_reg <= cfg_reg[rocc_cmd_rs1[3:0]];
                                else
                                    resp_data_reg <= 32'd0;
                                if (rocc_cmd_rs1 <= 32'd10)
                                    cfg_reg[rocc_cmd_rs1[3:0]] <= rocc_cmd_rs2;
                                state <= ST_RESP;
                            end
                            CMD_BIAS_WR: begin
                                bias_reg[rocc_cmd_rs1[3:0]] <= $signed(rocc_cmd_rs2[ACC_W-1:0]);
                                state <= ST_RESP;
                            end
                            CMD_PERF_RD: begin
                                unique case (rocc_cmd_rs1[4:0])
                                    5'd0: resp_data_reg <= total_busy_cycles;
                                    5'd1: resp_data_reg <= dma_cycles;
                                    5'd2: resp_data_reg <= mac_cycles;
                                    5'd3: resp_data_reg <= stall_cycles;
                                    5'd4: resp_data_reg <= commands_retired;
                                    5'd5: resp_data_reg <= dma_words_moved;
                                    5'd6: resp_data_reg <= {31'd0, error_flag};
                                    5'd7:  resp_data_reg <= state_cycles[ 0];  // ST_IDLE
                                    5'd8:  resp_data_reg <= state_cycles[ 1];  // ST_RESP
                                    5'd9:  resp_data_reg <= state_cycles[ 2];  // ST_LD_RUN
                                    5'd10: resp_data_reg <= state_cycles[ 3];  // ST_LD_WAIT
                                    5'd11: resp_data_reg <= state_cycles[ 4];  // ST_EX_CLEAR
                                    5'd12: resp_data_reg <= state_cycles[ 5];  // ST_EX_RD_IN
                                    5'd13: resp_data_reg <= state_cycles[ 6];  // ST_EX_CAP_IN
                                    5'd14: resp_data_reg <= state_cycles[ 7];  // ST_EX_RD_W
                                    5'd15: resp_data_reg <= state_cycles[ 8];  // ST_EX_CAP_W
                                    5'd16: resp_data_reg <= state_cycles[ 9];  // ST_EX_MAC_LOAD
                                    5'd17: resp_data_reg <= state_cycles[10];  // ST_EX_MAC_RUN
                                    5'd18: resp_data_reg <= state_cycles[11];  // ST_EX_NEXT
                                    5'd19: resp_data_reg <= state_cycles[12];  // ST_EX_PP
                                    5'd20: resp_data_reg <= state_cycles[13];  // ST_EX_WRITE
                                    default: resp_data_reg <= 32'd0;
                                endcase
                                state <= ST_RESP;
                            end
                            CMD_READ: begin
                                if (rocc_cmd_rs1[4])
                                    resp_data_reg <= raw_buf[rocc_cmd_rs1[3:0]];
                                else
                                    resp_data_reg <= {{(XLEN-DATA_W){out_buf[rocc_cmd_rs1[3:0]][DATA_W-1]}},
                                                      out_buf[rocc_cmd_rs1[3:0]]};
                                state <= ST_RESP;
                            end
                            CMD_LD_W, CMD_LD_A: begin
                                if (ld_len_c == 32'd0) begin
                                    resp_data_reg <= 32'd0;
                                    state <= ST_RESP;
                                end else begin
                                    dma_rem       <= rocc_cmd_rs2[31:16];
                                    dma_spad_addr <= rocc_cmd_rs2[15:0];
                                    dma_mem_addr  <= rocc_cmd_rs1;
                                    state <= ST_LD_RUN;
                                end
                            end
                            CMD_EXEC: begin
                                if (kcfg == 32'd0 || ncfg == 32'd0) begin
                                    resp_data_reg <= 32'd0;
                                    state <= ST_RESP;
                                end else begin
                                    ex_in_r  <= rocc_cmd_rs1[SPAD_ADDR_W-1:0];
                                    ex_w_r   <= rocc_cmd_rs2[16 +: SPAD_ADDR_W];
                                    ex_out_r <= rocc_cmd_rs2[SPAD_ADDR_W-1:0];
                                    ex_k_r   <= kcfg;
                                    ex_n_r   <= ncfg;
                                    ex_wpr_r <= wpr_c;
                                    ex_ng_r  <= ng_c;
                                    ex_group <= 3'd0;
                                    ex_ktile <= 32'd0;
                                    state <= ST_EX_CLEAR;
                                end
                            end
                            default: state <= ST_IDLE;
                        endcase
                    end
                end

                ST_RESP: begin
                    if (rocc_resp_ready)
                        state <= ST_IDLE;
                end

                ST_LD_RUN: begin
                    if (mem_req_valid && mem_req_ready)
                        state <= ST_LD_WAIT;
                end

                ST_LD_WAIT: begin
                    if (mem_resp_valid) begin
                        if (dma_rem == 16'd1) begin
                            dma_rem <= 16'd0;
                            resp_data_reg <= 32'd0;
                            state <= ST_RESP;
                        end else begin
                            dma_rem       <= dma_rem - 16'd1;
                            dma_spad_addr <= dma_spad_addr + 16'd1;
                            dma_mem_addr  <= dma_mem_addr + 32'd4;
                            state <= ST_LD_RUN;
                        end
                    end
                end

                ST_EX_CLEAR: begin
                    ex_ktile <= 32'd0;
                    ex_wcol  <= 2'd0;   // reset before merged read/capture pipeline
                    state <= ST_EX_CAP_IN;
                end

                ST_EX_RD_IN: begin
                    ex_wcol <= 2'd0;
                    state <= ST_EX_CAP_IN;
                end

                ST_EX_CAP_IN: begin
                    act_word <= spad_rdata[31:0];
                    state <= ST_EX_CAP_W;
                end

                ST_EX_CAP_W: begin
                    w_word[ex_wcol] <= spad_rdata[31:0];
                    if (ex_wcol == 2'd3)
                        state <= ST_EX_MAC_LOAD;
                    else begin
                        ex_wcol <= ex_wcol + 2'd1;
                        state <= ST_EX_CAP_W;
                    end
                end

                ST_EX_MAC_LOAD: begin
                    state <= ST_EX_MAC_RUN;
                end

                ST_EX_MAC_RUN: begin
                    state <= ST_EX_NEXT;
                end

                ST_EX_NEXT: begin
                    if (ex_wpr_inc < ex_wpr_r) begin
                        ex_ktile <= ex_wpr_inc;
                        state <= ST_EX_RD_IN;
                    end else begin
                        pp_col <= 3'd0;
                        pending_pp <= 1'b0;
                        state <= ST_EX_PP;
                    end
                end

                ST_EX_PP: begin
                    if (pp_col < 3'd4) begin
                        raw_buf[{ex_group[1:0], pp_col[1:0]}] <= raw_sum_c;
                        if (pending_pp)
                            out_buf[{ex_group[1:0], cap_col}] <= pp_out;
                        cap_col <= pp_col[1:0];
                        pending_pp <= 1'b1;
                        pp_col <= pp_col + 3'd1;
                    end else begin
                        if (pending_pp)
                            out_buf[{ex_group[1:0], cap_col}] <= pp_out;
                        pending_pp <= 1'b0;
                        state <= ST_EX_WRITE;
                    end
                end

                ST_EX_WRITE: begin
                    if (({1'b0, ex_group} + 4'd1) < {1'b0, ex_ng_r}) begin
                        ex_group <= ex_group + 3'd1;
                        state <= ST_EX_CLEAR;
                    end else begin
                        resp_data_reg <= 32'd0;
                        state <= ST_RESP;
                    end
                end

                default: state <= ST_IDLE;
            endcase
        end
    end

    // ---------------- Sticky error flag ----------------
    always_ff @(posedge clk) begin
        if (reset)
            error_flag <= 1'b0;
        else if (cmd_accept && cmd_ok && rocc_cmd_funct7 == CMD_CFG && rocc_cmd_rs1 == 32'd15)
            error_flag <= 1'b0;
        else if (cmd_reject || (state == ST_EX_MAC_RUN && mac_ovf))
            error_flag <= 1'b1;
    end

    assign cur_state_idx = state_idx(state);

    // rocc_cmd_ready only when idle
    assign rocc_cmd_ready = (state == ST_IDLE);

// rocc_busy high whenever the accelerator is not idle
    assign rocc_busy = (state != ST_IDLE);

    // Unused-input/state hygiene to avoid lint warnings.
    logic _unused;
    assign _unused = ^{pp_sat, mac_acc_out, spad_rdata[31:0], rocc_cmd_rd_r,
                       ex_ng_r, raw_buf[0], pp_col_cur, ex_oaddr_c,
                       wpr_c[31], ncfg[31:4], out_col_c[3:2], ld_dst_end_c[31], w_addr_wide[63:SPAD_ADDR_W],
                       cfg_reg[11], cfg_reg[12], cfg_reg[13], cfg_reg[14]};

endmodule
