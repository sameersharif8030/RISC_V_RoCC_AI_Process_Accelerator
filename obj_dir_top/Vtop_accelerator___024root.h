// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design internal header
// See Vtop_accelerator.h for the primary calling header

#ifndef VERILATED_VTOP_ACCELERATOR___024ROOT_H_
#define VERILATED_VTOP_ACCELERATOR___024ROOT_H_  // guard

#include "verilated.h"
class Vtop_accelerator_mac_pe;


class Vtop_accelerator__Syms;

class alignas(VL_CACHE_LINE_BYTES) Vtop_accelerator___024root final {
  public:
    // CELLS
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    Vtop_accelerator_mac_pe* __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe;

    // TOP LEVEL PORTS
    union {
        struct {
            VL_IN8(clk,0,0);
            VL_IN8(reset,0,0);
            VL_IN8(cmd_valid,0,0);
            VL_OUT8(cmd_ready,0,0);
            VL_IN8(cmd_opcode,6,0);
            VL_IN8(cmd_funct7,6,0);
            VL_IN8(cmd_funct3,2,0);
            VL_IN(cmd_rs1,31,0);
            VL_IN(cmd_rs2,31,0);
            VL_IN8(cmd_rd,4,0);
            VL_OUT8(resp_valid,0,0);
            VL_IN8(resp_ready,0,0);
            VL_OUT8(resp_rd,4,0);
            VL_OUT(resp_data,31,0);
            VL_OUT8(mem_req_valid,0,0);
            VL_IN8(mem_req_ready,0,0);
            VL_OUT(mem_req_addr,31,0);
            VL_OUT8(mem_req_wen,0,0);
            VL_OUT(mem_req_wdata,31,0);
            VL_IN8(mem_resp_valid,0,0);
            VL_IN(mem_resp_rdata,31,0);
        } __VprimaryPorts;
    };

    // TRIVIALLY CONSTRUCTIBLE STATE
    ::CData/*2:0*/ top_accelerator__DOT__dma_state;
    ::CData/*3:0*/ top_accelerator__DOT__state;
    ::CData/*0:0*/ top_accelerator__DOT__mac_en;
    ::CData/*0:0*/ top_accelerator__DOT__mac_clear_acc;
    ::CData/*7:0*/ top_accelerator__DOT__pp_shift;
    ::CData/*0:0*/ top_accelerator__DOT__pp_en;
    ::CData/*0:0*/ top_accelerator__DOT__spad_we;
    ::CData/*0:0*/ top_accelerator__DOT__error_set;
    ::CData/*1:0*/ top_accelerator__DOT__exec_col;
    ::CData/*1:0*/ top_accelerator__DOT__pp_col;
    ::CData/*1:0*/ top_accelerator__DOT__cap_col;
    ::CData/*1:0*/ top_accelerator__DOT__dly_pp_col;
    ::CData/*0:0*/ top_accelerator__DOT__pending_pp;
    ::CData/*7:0*/ top_accelerator__DOT__pp_inst__DOT__out;
    ::CData/*0:0*/ __Vdfg_Regularize_623;
    ::CData/*0:0*/ __Vdfg_Regularize_624;
    ::CData/*0:0*/ __Vdfg_Regularize_625;
    ::CData/*0:0*/ __Vdfg_Regularize_626;
    ::CData/*3:0*/ __Vdfg_Regularize_628;
    ::CData/*0:0*/ __Vdfg_Regularize_629;
    ::CData/*0:0*/ __Vdfg_Regularize_630;
    ::CData/*0:0*/ __Vdfg_Regularize_631;
    ::CData/*0:0*/ __Vdfg_Regularize_632;
    ::CData/*3:0*/ __Vdly__top_accelerator__DOT__state_4;
    ::CData/*1:0*/ __Vdly__top_accelerator__DOT__exec_col_5;
    ::CData/*0:0*/ __Vtrigprevexpr___TOP__clk__0;
    ::CData/*0:0*/ __Vtrigprevexpr___TOP__reset__0;
    ::CData/*0:0*/ __Vtrigprevexpr___TOP__cmd_valid__0;
    ::CData/*6:0*/ __Vtrigprevexpr___TOP__cmd_opcode__0;
    ::CData/*6:0*/ __Vtrigprevexpr___TOP__cmd_funct7__0;
    ::CData/*2:0*/ __Vtrigprevexpr___TOP__cmd_funct3__0;
    ::CData/*4:0*/ __Vtrigprevexpr___TOP__cmd_rd__0;
    ::CData/*0:0*/ __Vtrigprevexpr___TOP__resp_ready__0;
    ::CData/*0:0*/ __Vtrigprevexpr___TOP__mem_req_ready__0;
    ::CData/*0:0*/ __Vtrigprevexpr___TOP__mem_resp_valid__0;
    ::CData/*0:0*/ __Vtrigprevexpr___TOP__clk__1;
    ::SData/*15:0*/ top_accelerator__DOT__dma_words_remaining;
    ::SData/*15:0*/ top_accelerator__DOT__dma_spad_addr;
    ::SData/*9:0*/ top_accelerator__DOT__spad_addr;
    ::IData/*31:0*/ top_accelerator__DOT__dma_mem_addr;
    ::IData/*31:0*/ top_accelerator__DOT__pp_acc;
    ::IData/*31:0*/ top_accelerator__DOT__pp_bias;
    ::IData/*31:0*/ top_accelerator__DOT__spad_wdata;
    ::IData/*31:0*/ top_accelerator__DOT__spad_inst__DOT__rdata;
    ::IData/*31:0*/ __Vdfg_Regularize_634;
    ::IData/*31:0*/ __Vtrigprevexpr___TOP__cmd_rs1__0;
    ::IData/*31:0*/ __Vtrigprevexpr___TOP__cmd_rs2__0;
    ::IData/*31:0*/ __Vtrigprevexpr___TOP__mem_resp_rdata__0;
    ::VlUnpacked<::IData/*31:0*/, 16> top_accelerator__DOT__cfg_reg;
    ::VlUnpacked<::IData/*31:0*/, 4> top_accelerator__DOT__bias_reg;
    ::VlUnpacked<::CData/*7:0*/, 4> top_accelerator__DOT__out_buf;
    ::VlUnpacked<::IData/*31:0*/, 512> top_accelerator__DOT__spad_inst__DOT__bank0;
    ::VlUnpacked<::IData/*31:0*/, 512> top_accelerator__DOT__spad_inst__DOT__bank1;
    ::VlUnpacked<::QData/*63:0*/, 1> __VstlTriggered;
    ::VlUnpacked<::QData/*63:0*/, 2> __VicoTriggered;
    ::VlUnpacked<::QData/*63:0*/, 1> __VactTriggered;
    ::VlUnpacked<::QData/*63:0*/, 1> __VnbaTriggered;

    // INTERNAL VARIABLES
    Vtop_accelerator__Syms* vlSymsp;
    const char* vlNamep;

    // CONSTRUCTORS
    Vtop_accelerator___024root(Vtop_accelerator__Syms* symsp, const char* namep);
    ~Vtop_accelerator___024root();
    VL_UNCOPYABLE(Vtop_accelerator___024root);
    VL_UNMOVABLE(Vtop_accelerator___024root);

    // INTERNAL METHODS
};


#endif  // guard
