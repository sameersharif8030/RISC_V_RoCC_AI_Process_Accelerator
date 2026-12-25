// mac_array.sv — Parameterized ARRAY_N x ARRAY_N output-stationary INT8 MAC array.
// Output-stationary dataflow:
//   PE[r][c] owns output column c and accumulates over input dimension r.
//   Weight w[r][c] is stationary at PE[r][c]: loaded once when w_load is high,
//   then held across all MAC cycles.
//   Activation a_in[r] is broadcast across row r.
//   Over K cycles, activation a[0..K-1] is presented row by row; each column c
//   accumulates sum_r a[r] * w[r][c].
// Synchronous active-high reset. Single clock, no CDC.
module mac_array #(
    parameter ARRAY_N = 4,
    parameter DATA_W  = 8,
    parameter ACC_W   = 32
) (
    input  logic                           clk,
    input  logic                           reset,   // active high
    input  logic                           en,      // accumulate this cycle
    input  logic                           clear_acc, // synchronous: all acc <= 0
    input  logic signed [DATA_W-1:0]       a_in [ARRAY_N], // activation per row
    input  logic signed [DATA_W-1:0]       w    [ARRAY_N][ARRAY_N], // weight input
    input  logic                           w_load,  // load weights into stationary regs this cycle
    output logic signed [ACC_W-1:0]        acc_out [ARRAY_N], // one per column
    output logic                           ovf      // OR of any PE ovf this cycle
);

    logic signed [ACC_W-1:0] pe_acc   [ARRAY_N][ARRAY_N];
    logic                    pe_ovf   [ARRAY_N][ARRAY_N];
    logic signed [DATA_W-1:0] w_reg   [ARRAY_N][ARRAY_N]; // stationary weights

    // Weight load: capture w into stationary registers when w_load is high.
    genvar gwr, gwc;
    generate
        for (gwr = 0; gwr < ARRAY_N; gwr++) begin : gen_wload_row
            for (gwc = 0; gwc < ARRAY_N; gwc++) begin : gen_wload_col
                always_ff @(posedge clk) begin
                    if (reset)
                        w_reg[gwr][gwc] <= '0;
                    else if (w_load)
                        w_reg[gwr][gwc] <= w[gwr][gwc];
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
                    .a(a_in[gr]),     // activation broadcast across row
                    .b(w_reg[gr][gc]), // weight stationary at this PE
                    .acc(pe_acc[gr][gc]),
                    .ovf(pe_ovf[gr][gc])
                );
            end
        end
    endgenerate

    // Column output: acc_out[c] = sum_r pe_acc[r][c] (reduce across rows).
    always_comb begin
        for (int c = 0; c < ARRAY_N; c++) begin
            acc_out[c] = '0;
            for (int r = 0; r < ARRAY_N; r++)
                acc_out[c] = acc_out[c] + pe_acc[r][c];
        end
    end

    // ovf = OR of any PE ovf this cycle (works for any ARRAY_N).
    logic [ARRAY_N*ARRAY_N-1:0] ovf_vec;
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
    always_comb begin
        for (int i = 0; i < ARRAY_N; i++)
            if ($isunknown(acc_out[i]))
                $error("mac_array: X detected on acc_out[%0d]", i);
    end

endmodule
