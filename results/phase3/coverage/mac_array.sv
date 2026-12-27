//      // verilator_coverage annotation
        // mac_array.sv — Parameterized ARRAY_N x ARRAY_N output-stationary INT8 MAC array.
        // Output-stationary dataflow:
        //   PE[r][c] owns output column c and accumulates over input dimension r.
        //   Weight w[r][c] is stationary at PE[r][c]: loaded once when w_load is high,
        //   then held across all MAC cycles.
        //   Activation a_in[r] is broadcast across row r.
        //   Over K cycles, activation a[0..K-1] is presented row by row; each column c
        //   accumulates sum_r a[r] * w[r][c].
        // Ports are FLAT packed vectors (a_in: [ARRAY_N*DATA_W-1:0], w:
        // [ARRAY_N*ARRAY_N*DATA_W-1:0]) to avoid Verilator 5.054 internal errors with
        // arrays of vectors as module ports. Internal grids use packed 2D arrays so
        // every port connection is a single vector.
        // Synchronous active-high reset. Single clock, no CDC.
        module mac_array #(
            parameter int ARRAY_N = 4,
            parameter int DATA_W  = 8,
            parameter int ACC_W   = 32
        ) (
 859371     input  logic                           clk,
 002113     input  logic                           reset,   // active high
 026533     input  logic                           en,      // accumulate this cycle
 007940     input  logic                           clear_acc, // synchronous: all acc <= 0
 013584     input  logic signed [ARRAY_N*DATA_W-1:0]  a_in, // row-major activations
 049589     input  logic signed [ARRAY_N*ARRAY_N*DATA_W-1:0] w, // row-major weights
 026533     input  logic                           w_load,  // load weights into stationary regs this cycle
 029880     output logic signed [ARRAY_N*ACC_W-1:0] acc_out, // per-column, packed [c][ACC_W-1:0]
%000000     output logic                           ovf      // OR of any PE ovf this cycle
        );
        
            // Packed 2D grids (each element is a single vector -> valid port connection).
 013584     logic signed [ARRAY_N-1:0][DATA_W-1:0]   a_in_grid;
 013444     logic signed [ARRAY_N-1:0][ARRAY_N-1:0][DATA_W-1:0] w_in_grid;
        
 000001     always_comb begin
 000004         for (int r = 0; r < ARRAY_N; r++) begin
 000004             a_in_grid[r] = a_in[r*DATA_W +: DATA_W];
 000016             for (int c = 0; c < ARRAY_N; c++)
 000016                 w_in_grid[r][c] = w[(r*ARRAY_N + c)*DATA_W +: DATA_W];
                end
            end
        
            logic signed [ACC_W-1:0] pe_acc   [ARRAY_N-1:0][ARRAY_N-1:0];
%000000     logic                    pe_ovf   [ARRAY_N-1:0][ARRAY_N-1:0];
 007206     logic signed [DATA_W-1:0] w_reg   [ARRAY_N-1:0][ARRAY_N-1:0]; // stationary weights
        
            // Weight load: capture w into stationary registers when w_load is high.
            genvar gwr, gwc;
            generate
 424528         for (gwr = 0; gwr < ARRAY_N; gwr++) begin : gen_wload_row
 424528             for (gwc = 0; gwc < ARRAY_N; gwc++) begin : gen_wload_col
 13749936                 always_ff @(posedge clk) begin
 033808                     if (reset)
 033808                         w_reg[gwr][gwc] <= '0;
 13291600                     else if (w_load)
 424528                         w_reg[gwr][gwc] <= w_in_grid[gwr][gwc];
                        end
                    end
                end
            endgenerate
        
            genvar gr, gc;
            generate
                for (gr = 0; gr < ARRAY_N; gr++) begin : gen_row
                    for (gc = 0; gc < ARRAY_N; gc++) begin : gen_col
                        mac_pe #(.DATA_W(DATA_W), .ACC_W(ACC_W)) pe (
                            .clk(clk),
                            .reset(reset),
                            .en(en),
                            .clear_acc(clear_acc),
                            .a(a_in_grid[gr]),     // activation broadcast across row (single vector)
                            .b(w_reg[gr][gc]),     // weight stationary at this PE (single vector)
                            .acc(pe_acc[gr][gc]),
                            .ovf(pe_ovf[gr][gc])
                        );
                    end
                end
            endgenerate
        
            // Column output: acc_out[c] = sum_r pe_acc[r][c] (reduce across rows).
 000001     always_comb begin
 000004         for (int c = 0; c < ARRAY_N; c++) begin
 000004             acc_out[c*ACC_W +: ACC_W] = '0;
 000016             for (int r = 0; r < ARRAY_N; r++)
 000016                 acc_out[c*ACC_W +: ACC_W] = acc_out[c*ACC_W +: ACC_W] + pe_acc[r][c];
                end
            end
        
            // ovf = OR of any PE ovf this cycle (works for any ARRAY_N).
%000000     logic [ARRAY_N*ARRAY_N-1:0] ovf_vec;
            genvar gor, goc;
            generate
                for (gor = 0; gor < ARRAY_N; gor++) begin : gen_ovf_row
                    for (goc = 0; goc < ARRAY_N; goc++) begin : gen_ovf_col
                        assign ovf_vec[gor*ARRAY_N + goc] = pe_ovf[gor][goc];
                    end
                end
            endgenerate
            assign ovf = |ovf_vec;
        
            // No X on outputs after reset.
 000001     always_comb begin
 000004         for (int i = 0; i < ARRAY_N; i++)
 000004             if ($isunknown(acc_out[i*ACC_W +: ACC_W]))
                        $error("mac_array: X detected on acc_out[%0d]", i);
            end
        
        endmodule
        
