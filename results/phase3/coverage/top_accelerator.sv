//      // verilator_coverage annotation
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
 859371     input  logic                   clk,
 002113     input  logic                   reset,
        
            // ---------------- RoCC command (host -> accel) ----------------
 116817     input  logic                   cmd_valid,
 116232     output logic                   cmd_ready,
~002181     input  logic [6:0]             cmd_opcode,
~006444     input  logic [6:0]             cmd_funct7,
 004331     input  logic [2:0]             cmd_funct3,
~028907     input  logic [XLEN-1:0]        cmd_rs1,
 015047     input  logic [XLEN-1:0]        cmd_rs2,
~003175     input  logic [4:0]             cmd_rd,
        
            // ---------------- RoCC response (accel -> host) ----------------
 116229     output logic                   resp_valid,
 116814     input  logic                   resp_ready,
~003175     output logic [4:0]             resp_rd,
 016456     output logic [XLEN-1:0]        resp_data,
        
            // ---------------- DMA memory port ----------------
 071641     output logic                   mem_req_valid,
 014707     input  logic                   mem_req_ready,
~034710     output logic [31:0]            mem_req_addr,
%000000     output logic                   mem_req_wen,
%000000     output logic [31:0]            mem_req_wdata,
 071640     input  logic                   mem_resp_valid,
 018527     input  logic [31:0]            mem_resp_rdata
        );
        
            localparam int SPAD_ADDR_W = $clog2(SPAD_DEPTH);
            localparam int MAX_COLS    = 16;
        
            // This implementation packs four int8 lanes per 32-bit word and executes
            // ARRAY_N=4 columns per output group. Guard unsupported elaboration.
 000001     initial begin
 000001         if (ARRAY_N != 4)
                    $error("top_accelerator: this build supports ARRAY_N=4");
 000001         if (DATA_W != 8 || ACC_W != 32)
                    $error("top_accelerator: this build supports DATA_W=8, ACC_W=32");
 000001         if (SPAD_ADDR_W > 16)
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
        
 002288     logic opcode_ok, funct7_ok, funct3_ok;
 004331     logic xd, xs1, xs2;
            assign {xd, xs1, xs2} = cmd_funct3;
            assign opcode_ok = (cmd_opcode == 7'h0B);
            assign funct7_ok = (cmd_funct7 <= CMD_PERF_RD);
        
 020953     always_comb begin
 020953         unique case (cmd_funct7)
 004977             CMD_CFG:     funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
 002565             CMD_LD_W:    funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
 003351             CMD_LD_A:    funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
 003180             CMD_EXEC:    funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
 003249             CMD_READ:    funct3_ok = (xd == 1'b1 && xs1 == 1'b1 && xs2 == 1'b0);
 002198             CMD_BIAS_WR: funct3_ok = (xd == 1'b0 && xs1 == 1'b1 && xs2 == 1'b1);
 001354             CMD_PERF_RD: funct3_ok = (xd == 1'b1 && xs1 == 1'b1 && xs2 == 1'b0);
 000079             default:     funct3_ok = 1'b0;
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
~000967     logic signed [DATA_W-1:0] out_buf [0:MAX_COLS-1];
            logic signed [ACC_W-1:0] raw_buf [0:MAX_COLS-1];
        
            // ---------------- Sticky error flag / perf counters ----------------
 000577     logic error_flag;
~370476     logic [31:0] total_busy_cycles, dma_cycles, mac_cycles;
~058655     logic [31:0] stall_cycles, commands_retired, dma_words_moved;
        
 1198670     function automatic logic [31:0] sat_inc(input logic [31:0] v);
 1198670         sat_inc = (v == 32'hFFFF_FFFF) ? v : (v + 32'd1);
            endfunction
        
            // ---------------- Response registers ----------------
~003175     logic [4:0]       resp_rd_reg;
 016456     logic [XLEN-1:0]  resp_data_reg;
        
            // ---------------- FSM state ----------------
            typedef enum logic [3:0] {
                ST_IDLE, ST_RESP,
                ST_LD_RUN, ST_LD_WAIT,
                ST_EX_CLEAR, ST_EX_RD_IN, ST_EX_CAP_IN,
                ST_EX_RD_W, ST_EX_CAP_W,
                ST_EX_MAC_LOAD, ST_EX_MAC_RUN, ST_EX_NEXT,
                ST_EX_PP, ST_EX_WRITE
            } state_t;
 354483     state_t state;
        
            // ---------------- Captured command / state ----------------
~003175     logic [4:0]       cmd_rd_r;
~036930     logic [15:0]      dma_rem;
~035263     logic [15:0]      dma_spad_addr;
~034710     logic [31:0]      dma_mem_addr;
~001258     logic [SPAD_ADDR_W-1:0] ex_in_r, ex_w_r, ex_out_r;
~001118     logic [31:0]      ex_k_r, ex_n_r, ex_wpr_r;
 001065     logic [2:0]       ex_ng_r;
~003172     logic [2:0]       ex_group;
 053066     logic [1:0]       ex_wcol;
~011210     logic [31:0]      ex_ktile;
 007065     logic [31:0]      act_word;
 007206     logic [31:0]      w_word [0:3];
 015878     logic [2:0]       pp_col;
 015878     logic [1:0]       cap_col;
 007939     logic             pending_pp;
        
            // ---------------- Validation / decode combinational ----------------
 116817     logic cmd_base_ok, cmd_range_ok, cmd_ok, cmd_accept, cmd_reject;
~001500     logic [31:0] kcfg, ncfg, wpr_c, ng32;
~030407     logic [63:0] in_end, w_end, out_end, w_words_c;
 001070     logic [2:0]  ng_c;
~015047     logic [31:0] ld_len_c, ld_dst_c, ex_waddr_c, ex_oaddr_c;
~015549     logic [31:0] ld_dst_end_c;
        
 1211932     always_comb begin
 1211932         kcfg     = cfg_reg[3];
 1211932         ncfg     = cfg_reg[4];
 1211932         wpr_c    = (kcfg + 32'd3) >> 2;
 1211932         ng32     = (ncfg + 32'd3) >> 2;
 1211932         ng_c     = ng32[2:0];
 1211932         ld_len_c = {16'd0, cmd_rs2[31:16]};
 1211932         ld_dst_c = {16'd0, cmd_rs2[15:0]};
 1211932         ld_dst_end_c = ld_dst_c + ld_len_c;
 1211932         ex_waddr_c = {16'd0, cmd_rs2[31:16]};
 1211932         ex_oaddr_c = {16'd0, cmd_rs2[15:0]};
 1211932         w_words_c = {32'd0, ncfg} * {32'd0, wpr_c};
 1211932         in_end    = {32'd0, cmd_rs1} + {32'd0, wpr_c};
 1211932         w_end     = {32'd0, ex_waddr_c} + w_words_c;
 1211932         out_end   = {32'd0, ex_oaddr_c} + {32'd0, ng32};
 1211932         cmd_base_ok  = opcode_ok && funct7_ok && funct3_ok;
 1211932         cmd_range_ok = 1'b0;
        
 1211932         unique case (cmd_funct7)
 165797             CMD_CFG: begin
 165797                 cmd_range_ok = (cmd_rs1 < 32'd16);
                    end
 252705             CMD_LD_W, CMD_LD_A: begin
 002255                 if (ld_len_c == 32'd0) begin
 002255                     cmd_range_ok = 1'b1;  // zero-length DMA is a safe no-op
 000480                 end else if (cmd_rs1[1:0] != 2'b00) begin
 000480                     cmd_range_ok = 1'b0;  // memory address must be word-aligned
 249570                 end else if ((ld_dst_c < SPAD_DEPTH) && (ld_len_c <= SPAD_DEPTH) &&
 249570                              (ld_dst_end_c <= SPAD_DEPTH)) begin
 249570                     cmd_range_ok = 1'b1;
 000400                 end else begin
 000400                     cmd_range_ok = 1'b0;
                        end
                    end
 416405             CMD_EXEC: begin
 000010                 if (kcfg == 32'd0 || ncfg == 32'd0) begin
                            // k_len==0 / N==0 defined safe no-op
 000010                     cmd_range_ok = 1'b1;
 416385                 end else if (kcfg > (SPAD_DEPTH * 4) || ncfg > MAX_COLS) begin
 000010                     cmd_range_ok = 1'b0;
 416385                 end else begin
 416385                     cmd_range_ok = (cmd_rs1 < SPAD_DEPTH) &&
                                           (ex_waddr_c < SPAD_DEPTH) &&
                                           (ex_oaddr_c < SPAD_DEPTH) &&
                                           (in_end   <= 64'(SPAD_DEPTH)) &&
 416385                                    (w_end    <= 64'(SPAD_DEPTH)) &&
                                           (out_end  <= 64'(SPAD_DEPTH));
                        end
                    end
 271595             CMD_READ: begin
 271595                 cmd_range_ok = (cmd_rs1[31:5] == 27'd0) &&
 271595                                (ncfg != 32'd0) && (ncfg <= MAX_COLS) &&
                                       ({28'd0, cmd_rs1[3:0]} < ncfg);
                    end
 093240             CMD_BIAS_WR: begin
 093240                 cmd_range_ok = (cmd_rs1 < MAX_COLS);
                    end
 011795             CMD_PERF_RD: begin
 011795                 cmd_range_ok = (cmd_rs1 <= 32'd6);
                    end
 000395             default: cmd_range_ok = 1'b0;
                endcase
        
 1211932         cmd_ok     = cmd_base_ok && cmd_range_ok;
 1211932         cmd_accept = cmd_valid && cmd_ready;
 1211932         cmd_reject = cmd_accept && !cmd_ok;
            end
        
            // ---------------- MAC array + post_process wiring ----------------
 026533     logic                      mac_en, mac_clear_acc, mac_w_load;
 013584     logic signed [ARRAY_N*DATA_W-1:0]  mac_a_in;
 049589     logic signed [ARRAY_N*ARRAY_N*DATA_W-1:0] mac_w;
 029880     logic signed [ARRAY_N*ACC_W-1:0]   mac_acc_out;
%000000     logic                      mac_ovf;
        
 008867     logic signed [ACC_W-1:0]   pp_acc_c;
 008870     logic signed [ACC_W-1:0]   pp_bias_c;
 000974     logic [DATA_W-1:0]         pp_shift_c;
 007939     logic                      pp_en;
~006829     logic signed [DATA_W-1:0]  pp_out;
 005429     logic                      pp_sat;
 008886     logic signed [ACC_W-1:0]   raw_sum_c;
 015878     logic [2:0]                pp_col_cur;
        
            // ---------------- Scratchpad ----------------
 079579     logic                      spad_we;
 103159     logic [SPAD_ADDR_W-1:0]    spad_addr;
 039326     logic signed [31:0]        spad_wdata;
 074861     logic signed [31:0]        spad_rdata;
        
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
 053066     logic [3:0] out_col_c;
~033996     logic [63:0] w_addr_wide;
~011210     logic [31:0] ex_wpr_inc;
~002943     logic [31:0] out_word_c;
        
 000001     always_comb begin
 000001         out_col_c = {ex_group[1:0], ex_wcol};               // group*4 + wcol
 000001         w_addr_wide = {{(64-SPAD_ADDR_W){1'b0}}, ex_w_r} +
 000001                       ({60'd0, out_col_c} * {32'd0, ex_wpr_r}) +
 000001                       {32'd0, ex_ktile};
 000001         ex_wpr_inc = ex_ktile + 32'd1;
            end
        
            // Scratchpad read/write mux and MAC/post-process control
 1004756     always_comb begin
 1004756         spad_we    = 1'b0;
 1004756         spad_addr  = '0;
 1004756         spad_wdata = '0;
 1004756         mac_en        = 1'b0;
 1004756         mac_clear_acc = 1'b0;
 1004756         mac_w_load    = 1'b0;
 1004756         mac_w         = '0;
 1004756         mac_a_in      = '0;
 1004756         pp_en         = 1'b0;
 1004756         pp_acc_c      = '0;
 1004756         pp_bias_c     = '0;
 1004756         pp_shift_c    = cfg_reg[5][DATA_W-1:0];
 1004756         raw_sum_c     = '0;
 1004756         pp_col_cur    = pp_col;
 1004756         out_word_c    = 32'd0;
 4019024         for (int b = 0; b < 4; b++) begin
 2085192             if (({29'd0, ex_group} + b) < ex_n_r)
 2085192                 out_word_c[b*8 +: 8] = out_buf[{ex_group[1:0], b[1:0]}][7:0];
                end
        
 1004756         unique case (state)
 198180             ST_LD_WAIT: begin
 126540                 if (mem_resp_valid) begin
 071640                     spad_we    = 1'b1;
 071640                     spad_addr  = dma_spad_addr[SPAD_ADDR_W-1:0];
 071640                     spad_wdata = $signed(mem_resp_rdata);
                        end
                    end
 007940             ST_EX_CLEAR: begin
 007940                 mac_clear_acc = 1'b1;
                    end
 026533             ST_EX_RD_IN: begin
 026533                 spad_addr = ex_in_r + ex_ktile[SPAD_ADDR_W-1:0];
                    end
 106132             ST_EX_RD_W: begin
 106132                 spad_addr = w_addr_wide[SPAD_ADDR_W-1:0];
                    end
 026533             ST_EX_MAC_LOAD: begin
 026533                 mac_w_load = 1'b1;
                        // Pack w_word[c] lane r into PE[r][c] flat row-major layout
 026533                 mac_w[0*DATA_W +: DATA_W] = w_word[0][7:0];
 026533                 mac_w[1*DATA_W +: DATA_W] = w_word[1][7:0];
 026533                 mac_w[2*DATA_W +: DATA_W] = w_word[2][7:0];
 026533                 mac_w[3*DATA_W +: DATA_W] = w_word[3][7:0];
 026533                 mac_w[4*DATA_W +: DATA_W] = w_word[0][15:8];
 026533                 mac_w[5*DATA_W +: DATA_W] = w_word[1][15:8];
 026533                 mac_w[6*DATA_W +: DATA_W] = w_word[2][15:8];
 026533                 mac_w[7*DATA_W +: DATA_W] = w_word[3][15:8];
 026533                 mac_w[8*DATA_W +: DATA_W] = w_word[0][23:16];
 026533                 mac_w[9*DATA_W +: DATA_W] = w_word[1][23:16];
 026533                 mac_w[10*DATA_W +: DATA_W] = w_word[2][23:16];
 026533                 mac_w[11*DATA_W +: DATA_W] = w_word[3][23:16];
 026533                 mac_w[12*DATA_W +: DATA_W] = w_word[0][31:24];
 026533                 mac_w[13*DATA_W +: DATA_W] = w_word[1][31:24];
 026533                 mac_w[14*DATA_W +: DATA_W] = w_word[2][31:24];
 026533                 mac_w[15*DATA_W +: DATA_W] = w_word[3][31:24];
                    end
 026534             ST_EX_MAC_RUN: begin
 026534                 mac_en = 1'b1;
                        // activation lane r valid only if ktile*4+r < K
 106136                 for (int r = 0; r < 4; r++) begin
 098301                     if (((ex_ktile << 2) + r) < ex_k_r)
 098301                         mac_a_in[r*DATA_W +: DATA_W] = act_word[r*DATA_W +: DATA_W];
                            else
 007835                         mac_a_in[r*DATA_W +: DATA_W] = '0;
                        end
                    end
 039695             ST_EX_PP: begin
 031756                 if (pp_col < 3'd4) begin
 031756                     pp_en      = 1'b1;
 031756                     pp_acc_c   = mac_acc_out[pp_col[1:0]*ACC_W +: ACC_W];
 031756                     pp_bias_c  = bias_reg[{ex_group[1:0], pp_col[1:0]}];
 031756                     pp_shift_c = cfg_reg[5][DATA_W-1:0];
 031756                     raw_sum_c  = mac_acc_out[pp_col[1:0]*ACC_W +: ACC_W] +
 031756                                  bias_reg[{ex_group[1:0], pp_col[1:0]}];
                        end
                    end
 007939             ST_EX_WRITE: begin
 007939                 spad_we   = 1'b1;
 007939                 spad_addr = ex_out_r + {{(SPAD_ADDR_W-3){1'b0}}, ex_group};
 007939                 spad_wdata = $signed(out_word_c);
                    end
 565270             default: ;
                endcase
            end
        
            // ---------------- DMA request outputs ----------------
            assign mem_req_valid = (state == ST_LD_RUN) && (dma_rem != 16'd0);
            assign mem_req_addr  = dma_mem_addr;
            assign mem_req_wen   = 1'b0;
            assign mem_req_wdata = 32'd0;
        
            // ---------------- Response outputs ----------------
            assign resp_valid = (state == ST_RESP);
            assign resp_rd    = resp_rd_reg;
            assign resp_data  = resp_data_reg;
        
            // ---------------- Command accept / FSM / datapath sequential ----------------
 859371     always_ff @(posedge clk) begin
 857258         if (reset) begin
 002113             state           <= ST_IDLE;
 002113             cmd_rd_r        <= 5'd0;
 002113             resp_rd_reg     <= 5'd0;
 002113             resp_data_reg   <= '0;
 002113             dma_rem         <= 16'd0;
 002113             dma_spad_addr   <= 16'd0;
 002113             dma_mem_addr    <= 32'd0;
 002113             ex_in_r         <= '0;
 002113             ex_w_r          <= '0;
 002113             ex_out_r        <= '0;
 002113             ex_k_r          <= 32'd0;
 002113             ex_n_r          <= 32'd0;
 002113             ex_wpr_r        <= 32'd0;
 002113             ex_ng_r         <= 3'd0;
 002113             ex_group        <= 3'd0;
 002113             ex_wcol         <= 2'd0;
 002113             ex_ktile        <= 32'd0;
 002113             act_word        <= 32'd0;
 008452             for (int wi = 0; wi < 4; wi++) w_word[wi] <= 32'd0;
 002113             pp_col          <= 3'd0;
 002113             cap_col         <= 2'd0;
 002113             pending_pp      <= 1'b0;
 033808             for (int ci = 0; ci < 16; ci++) cfg_reg[ci] <= '0;
 033808             for (int bi = 0; bi < MAX_COLS; bi++) begin
 033808                 bias_reg[bi] <= '0;
 033808                 out_buf[bi]  <= '0;
 033808                 raw_buf[bi]  <= '0;
                    end
 002113             total_busy_cycles <= 32'd0;
 002113             dma_cycles        <= 32'd0;
 002113             mac_cycles        <= 32'd0;
 002113             stall_cycles      <= 32'd0;
 002113             commands_retired  <= 32'd0;
 002113             dma_words_moved   <= 32'd0;
 857258         end else begin
                    // Performance counters (hardware, independent of host mcycle)
 739848             if (state != ST_IDLE)
 739848                 total_busy_cycles <= sat_inc(total_busy_cycles);
 634140             if (state == ST_LD_RUN || state == ST_LD_WAIT)
 223118                 dma_cycles <= sat_inc(dma_cycles);
 830726             if (state == ST_EX_MAC_RUN)
 026532                 mac_cycles <= sat_inc(mac_cycles);
 835954             if ((mem_req_valid && !mem_req_ready) || (resp_valid && !resp_ready))
 021304                 stall_cycles <= sat_inc(stall_cycles);
 741030             if (state == ST_RESP && resp_ready)
 116228                 commands_retired <= sat_inc(commands_retired);
 785618             if (state == ST_LD_WAIT && mem_resp_valid)
 071640                 dma_words_moved <= sat_inc(dma_words_moved);
        
 857258             unique case (state)
 117410                 ST_IDLE: begin
 116231                     if (cmd_accept && cmd_ok) begin
 116231                         cmd_rd_r    <= cmd_rd;
 116231                         resp_rd_reg <= cmd_rd;
 116231                         resp_data_reg <= 32'd0;
 116231                         unique case (cmd_funct7)
 032147                             CMD_CFG: begin
 023168                                 if (cmd_rs1 <= 32'd10)
 023168                                     resp_data_reg <= cfg_reg[cmd_rs1[3:0]];
                                        else
 008979                                     resp_data_reg <= 32'd0;
 023168                                 if (cmd_rs1 <= 32'd10)
 023168                                     cfg_reg[cmd_rs1[3:0]] <= cmd_rs2;
 032147                                 state <= ST_RESP;
                                    end
 018565                             CMD_BIAS_WR: begin
 018565                                 bias_reg[cmd_rs1[3:0]] <= $signed(cmd_rs2[ACC_W-1:0]);
 018565                                 state <= ST_RESP;
                                    end
 002358                             CMD_PERF_RD: begin
 002358                                 unique case (cmd_rs1[2:0])
 000201                                     3'd0: resp_data_reg <= total_busy_cycles;
 000201                                     3'd1: resp_data_reg <= dma_cycles;
 000201                                     3'd2: resp_data_reg <= mac_cycles;
 000201                                     3'd3: resp_data_reg <= stall_cycles;
 000201                                     3'd4: resp_data_reg <= commands_retired;
 000201                                     3'd5: resp_data_reg <= dma_words_moved;
 001152                                     3'd6: resp_data_reg <= {31'd0, error_flag};
%000000                                     default: resp_data_reg <= 32'd0;
                                        endcase
 002358                                 state <= ST_RESP;
                                    end
 054243                             CMD_READ: begin
 027124                                 if (cmd_rs1[4])
 027119                                     resp_data_reg <= raw_buf[cmd_rs1[3:0]];
                                        else
 027124                                     resp_data_reg <= {{(XLEN-DATA_W){out_buf[cmd_rs1[3:0]][DATA_W-1]}},
 027124                                                       out_buf[cmd_rs1[3:0]]};
 054243                                 state <= ST_RESP;
                                    end
 005741                             CMD_LD_W, CMD_LD_A: begin
 005290                                 if (ld_len_c == 32'd0) begin
 000451                                     resp_data_reg <= 32'd0;
 000451                                     state <= ST_RESP;
 005290                                 end else begin
 005290                                     dma_rem       <= cmd_rs2[31:16];
 005290                                     dma_spad_addr <= cmd_rs2[15:0];
 005290                                     dma_mem_addr  <= cmd_rs1;
 005290                                     state <= ST_LD_RUN;
                                        end
                                    end
 003177                             CMD_EXEC: begin
 003175                                 if (kcfg == 32'd0 || ncfg == 32'd0) begin
 000002                                     resp_data_reg <= 32'd0;
 000002                                     state <= ST_RESP;
 003175                                 end else begin
 003175                                     ex_in_r  <= cmd_rs1[SPAD_ADDR_W-1:0];
 003175                                     ex_w_r   <= cmd_rs2[16 +: SPAD_ADDR_W];
 003175                                     ex_out_r <= cmd_rs2[SPAD_ADDR_W-1:0];
 003175                                     ex_k_r   <= kcfg;
 003175                                     ex_n_r   <= ncfg;
 003175                                     ex_wpr_r <= wpr_c;
 003175                                     ex_ng_r  <= ng_c;
 003175                                     ex_group <= 3'd0;
 003175                                     ex_ktile <= 32'd0;
 003175                                     state <= ST_EX_CLEAR;
                                        end
                                    end
%000000                             default: state <= ST_IDLE;
                                endcase
                            end
                        end
        
 116229                 ST_RESP: begin
 116228                     if (resp_ready)
 116228                         state <= ST_IDLE;
                        end
        
 092944                 ST_LD_RUN: begin
 071641                     if (mem_req_valid && mem_req_ready)
 071641                         state <= ST_LD_WAIT;
                        end
        
 130174                 ST_LD_WAIT: begin
 071640                     if (mem_resp_valid) begin
 066351                         if (dma_rem == 16'd1) begin
 005289                             dma_rem <= 16'd0;
 005289                             resp_data_reg <= 32'd0;
 005289                             state <= ST_RESP;
 066351                         end else begin
 066351                             dma_rem       <= dma_rem - 16'd1;
 066351                             dma_spad_addr <= dma_spad_addr + 16'd1;
 066351                             dma_mem_addr  <= dma_mem_addr + 32'd4;
 066351                             state <= ST_LD_RUN;
                                end
                            end
                        end
        
 007940                 ST_EX_CLEAR: begin
 007940                     ex_ktile <= 32'd0;
 007940                     state <= ST_EX_RD_IN;
                        end
        
 026533                 ST_EX_RD_IN: begin
 026533                     state <= ST_EX_CAP_IN;
                        end
        
 026533                 ST_EX_CAP_IN: begin
 026533                     act_word <= spad_rdata[31:0];
 026533                     ex_wcol <= 2'd0;
 026533                     state <= ST_EX_RD_W;
                        end
        
 106132                 ST_EX_RD_W: begin
 106132                     state <= ST_EX_CAP_W;
                        end
        
 106132                 ST_EX_CAP_W: begin
 106132                     w_word[ex_wcol] <= spad_rdata[31:0];
 079599                     if (ex_wcol == 2'd3)
 026533                         state <= ST_EX_MAC_LOAD;
 079599                     else begin
 079599                         ex_wcol <= ex_wcol + 2'd1;
 079599                         state <= ST_EX_RD_W;
                            end
                        end
        
 026533                 ST_EX_MAC_LOAD: begin
 026533                     state <= ST_EX_MAC_RUN;
                        end
        
 026532                 ST_EX_MAC_RUN: begin
 026532                     state <= ST_EX_NEXT;
                        end
        
 026532                 ST_EX_NEXT: begin
 018593                     if (ex_wpr_inc < ex_wpr_r) begin
 018593                         ex_ktile <= ex_wpr_inc;
 018593                         state <= ST_EX_RD_IN;
 007939                     end else begin
 007939                         pp_col <= 3'd0;
 007939                         pending_pp <= 1'b0;
 007939                         state <= ST_EX_PP;
                            end
                        end
        
 039695                 ST_EX_PP: begin
 031756                     if (pp_col < 3'd4) begin
 031756                         raw_buf[{ex_group[1:0], pp_col[1:0]}] <= raw_sum_c;
 023817                         if (pending_pp)
 023817                             out_buf[{ex_group[1:0], cap_col}] <= pp_out;
 031756                         cap_col <= pp_col[1:0];
 031756                         pending_pp <= 1'b1;
 031756                         pp_col <= pp_col + 3'd1;
 007939                     end else begin
~007939                         if (pending_pp)
 007939                             out_buf[{ex_group[1:0], cap_col}] <= pp_out;
 007939                         pending_pp <= 1'b0;
 007939                         state <= ST_EX_WRITE;
                            end
                        end
        
 007939                 ST_EX_WRITE: begin
 004765                     if (({1'b0, ex_group} + 4'd1) < {1'b0, ex_ng_r}) begin
 004765                         ex_group <= ex_group + 3'd1;
 004765                         state <= ST_EX_CLEAR;
 003174                     end else begin
 003174                         resp_data_reg <= 32'd0;
 003174                         state <= ST_RESP;
                            end
                        end
        
%000000                 default: state <= ST_IDLE;
                    endcase
                end
            end
        
            // ---------------- Sticky error flag ----------------
 859371     always_ff @(posedge clk) begin
 002113         if (reset)
 002113             error_flag <= 1'b0;
 000577         else if (cmd_accept && cmd_ok && cmd_funct7 == CMD_CFG && cmd_rs1 == 32'd15)
 000577             error_flag <= 1'b0;
 856095         else if (cmd_reject || (state == ST_EX_MAC_RUN && mac_ovf))
 000586             error_flag <= 1'b1;
            end
        
            // cmd_ready only when idle
            assign cmd_ready = (state == ST_IDLE);
        
            // Unused-input/state hygiene to avoid lint warnings.
            logic _unused;
            assign _unused = ^{pp_sat, mac_acc_out, spad_rdata[31:0], cmd_rd_r,
                               ex_ng_r, raw_buf[0], pp_col_cur, ex_oaddr_c,
                               wpr_c[31], ncfg[31:4], out_col_c[3:2], ld_dst_end_c[31], w_addr_wide[63:SPAD_ADDR_W],
                               cfg_reg[11], cfg_reg[12], cfg_reg[13], cfg_reg[14]};
        
        endmodule
        
