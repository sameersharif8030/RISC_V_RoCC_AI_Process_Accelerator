// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtop_accelerator.h for the primary calling header

#include "Vtop_accelerator__pch.h"

void Vtop_accelerator___024root___eval_sample(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_sample\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__ico(const ::VlUnpacked<::QData/*63:0*/, 2> &triggers, const ::std::string &tag);
#endif  // VL_DEBUG
bool Vtop_accelerator___024root___trigger_anySet__ico(const ::VlUnpacked<::QData/*63:0*/, 2> &in);

bool Vtop_accelerator___024root___eval_ico(Vtop_accelerator___024root* vlSelf, ::CData/*0:0*/ firstIteration) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_ico\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Locals
    ::CData/*0:0*/ __VicoExecute;
    // Body
    vlSelfRef.__VicoTriggered[1U] = ((0xfffffffffffffffeULL 
                                      & vlSelfRef.__VicoTriggered[1U]) 
                                     | (::IData)((::IData)(firstIteration)));
    {
        // Inlined CFunc: _eval_triggers_vec__ico
        vlSelfRef.__VicoTriggered[0U] = (::QData)((::IData)(
                                                            ((((vlSelfRef.__VprimaryPorts.mem_resp_rdata 
                                                                != vlSelfRef.__Vtrigprevexpr___TOP__mem_resp_rdata__0) 
                                                               << 0x0000000cU) 
                                                              | ((((((::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid) 
                                                                     != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__mem_resp_valid__0)) 
                                                                    << 3U) 
                                                                   | (((::IData)(vlSelfRef.__VprimaryPorts.mem_req_ready) 
                                                                       != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__mem_req_ready__0)) 
                                                                      << 2U)) 
                                                                  | ((((::IData)(vlSelfRef.__VprimaryPorts.resp_ready) 
                                                                       != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__resp_ready__0)) 
                                                                      << 1U) 
                                                                     | ((::IData)(vlSelfRef.__VprimaryPorts.cmd_rd) 
                                                                        != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__cmd_rd__0)))) 
                                                                 << 8U)) 
                                                             | ((((((vlSelfRef.__VprimaryPorts.cmd_rs2 
                                                                     != vlSelfRef.__Vtrigprevexpr___TOP__cmd_rs2__0) 
                                                                    << 3U) 
                                                                   | ((vlSelfRef.__VprimaryPorts.cmd_rs1 
                                                                       != vlSelfRef.__Vtrigprevexpr___TOP__cmd_rs1__0) 
                                                                      << 2U)) 
                                                                  | ((((::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3) 
                                                                       != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__cmd_funct3__0)) 
                                                                      << 1U) 
                                                                     | ((::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7) 
                                                                        != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__cmd_funct7__0)))) 
                                                                 << 4U) 
                                                                | (((((::IData)(vlSelfRef.__VprimaryPorts.cmd_opcode) 
                                                                      != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__cmd_opcode__0)) 
                                                                     << 3U) 
                                                                    | (((::IData)(vlSelfRef.__VprimaryPorts.cmd_valid) 
                                                                        != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__cmd_valid__0)) 
                                                                       << 2U)) 
                                                                   | ((((::IData)(vlSelfRef.__VprimaryPorts.reset) 
                                                                        != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__reset__0)) 
                                                                       << 1U) 
                                                                      | ((::IData)(vlSelfRef.__VprimaryPorts.clk) 
                                                                         != (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__clk__0))))))));
        vlSelfRef.__Vtrigprevexpr___TOP__clk__0 = vlSelfRef.__VprimaryPorts.clk;
        vlSelfRef.__Vtrigprevexpr___TOP__reset__0 = vlSelfRef.__VprimaryPorts.reset;
        vlSelfRef.__Vtrigprevexpr___TOP__cmd_valid__0 
            = vlSelfRef.__VprimaryPorts.cmd_valid;
        vlSelfRef.__Vtrigprevexpr___TOP__cmd_opcode__0 
            = vlSelfRef.__VprimaryPorts.cmd_opcode;
        vlSelfRef.__Vtrigprevexpr___TOP__cmd_funct7__0 
            = vlSelfRef.__VprimaryPorts.cmd_funct7;
        vlSelfRef.__Vtrigprevexpr___TOP__cmd_funct3__0 
            = vlSelfRef.__VprimaryPorts.cmd_funct3;
        vlSelfRef.__Vtrigprevexpr___TOP__cmd_rs1__0 
            = vlSelfRef.__VprimaryPorts.cmd_rs1;
        vlSelfRef.__Vtrigprevexpr___TOP__cmd_rs2__0 
            = vlSelfRef.__VprimaryPorts.cmd_rs2;
        vlSelfRef.__Vtrigprevexpr___TOP__cmd_rd__0 
            = vlSelfRef.__VprimaryPorts.cmd_rd;
        vlSelfRef.__Vtrigprevexpr___TOP__resp_ready__0 
            = vlSelfRef.__VprimaryPorts.resp_ready;
        vlSelfRef.__Vtrigprevexpr___TOP__mem_req_ready__0 
            = vlSelfRef.__VprimaryPorts.mem_req_ready;
        vlSelfRef.__Vtrigprevexpr___TOP__mem_resp_valid__0 
            = vlSelfRef.__VprimaryPorts.mem_resp_valid;
        vlSelfRef.__Vtrigprevexpr___TOP__mem_resp_rdata__0 
            = vlSelfRef.__VprimaryPorts.mem_resp_rdata;
    }
#ifdef VL_DEBUG
    if (VL_UNLIKELY(vlSymsp->_vm_contextp__->debug())) {
        Vtop_accelerator___024root___dump_triggers__ico(vlSelfRef.__VicoTriggered, "ico"s);
    }
#endif
    __VicoExecute = Vtop_accelerator___024root___trigger_anySet__ico(vlSelfRef.__VicoTriggered);
    if (__VicoExecute) {
        {
            // Inlined CFunc: _eval_body__ico
            if ((((0x0000000000000800ULL & vlSelfRef.__VicoTriggered[0U])) != 0ULL)) {
                {
                    // Inlined CFunc: _ico_comb__TOP__0
                    vlSelfRef.top_accelerator__DOT__spad_we 
                        = (::IData)((((2U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                                      & (::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)) 
                                     & (8U != (::IData)(vlSelfRef.top_accelerator__DOT__state))));
                    vlSelfRef.__Vdfg_Regularize_632 
                        = (::IData)(((2U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                                     & (::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)));
                }
            }
            if ((((0x0000000000000020ULL & vlSelfRef.__VicoTriggered[0U])) != 0ULL)) {
                {
                    // Inlined CFunc: _ico_comb__TOP__1
                    vlSelfRef.__Vdfg_Regularize_630 
                        = (::IData)((3U == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3)));
                    vlSelfRef.__Vdfg_Regularize_631 
                        = (::IData)((6U == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3)));
                }
            }
            if ((((0x0000000000001800ULL & vlSelfRef.__VicoTriggered[0U])) != 0ULL)) {
                {
                    // Inlined CFunc: _ico_comb__TOP__2
                    vlSelfRef.top_accelerator__DOT__spad_wdata 
                        = (vlSelfRef.__VprimaryPorts.mem_resp_rdata 
                           & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_632))));
                }
            }
            if ((((0x0000000000000840ULL & vlSelfRef.__VicoTriggered[0U])) != 0ULL)) {
                {
                    // Inlined CFunc: _ico_comb__TOP__3
                    vlSelfRef.top_accelerator__DOT__spad_addr 
                        = (0x000003ffU & ((8U == (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                           ? vlSelfRef.__VprimaryPorts.cmd_rs1
                                           : ((::IData)(vlSelfRef.top_accelerator__DOT__dma_spad_addr) 
                                              & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_632))))));
                }
            }
            if ((((0x000000000000003cULL & vlSelfRef.__VicoTriggered[0U])) != 0ULL)) {
                {
                    // Inlined CFunc: _ico_comb__TOP__4
                    vlSelfRef.top_accelerator__DOT__error_set 
                        = ((~ (::IData)((((0x0bU == (::IData)(vlSelfRef.__VprimaryPorts.cmd_opcode)) 
                                          & (0U == 
                                             (0x78U 
                                              & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)))) 
                                         & ((6U >= (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)) 
                                            & ((4U 
                                                & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))
                                                ? (
                                                   (2U 
                                                    & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))
                                                    ? 
                                                   ((~ (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)) 
                                                    & (::IData)(vlSelfRef.__Vdfg_Regularize_631))
                                                    : 
                                                   ((1U 
                                                     & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))
                                                     ? (::IData)(vlSelfRef.__Vdfg_Regularize_630)
                                                     : (::IData)(vlSelfRef.__Vdfg_Regularize_631)))
                                                : (::IData)(vlSelfRef.__Vdfg_Regularize_630)))))) 
                           & (::IData)(vlSelfRef.__VprimaryPorts.cmd_valid));
                    vlSelfRef.__VprimaryPorts.cmd_ready 
                        = ((~ (::IData)(vlSelfRef.top_accelerator__DOT__error_set)) 
                           & ((0U == (::IData)(vlSelfRef.top_accelerator__DOT__state)) 
                              | (1U == (::IData)(vlSelfRef.top_accelerator__DOT__state))));
                }
            }
        }
    }
    return (__VicoExecute);
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__act(const ::VlUnpacked<::QData/*63:0*/, 1> &triggers, const ::std::string &tag);
#endif  // VL_DEBUG
void Vtop_accelerator___024root___trigger_orInto__act_vec_vec(::VlUnpacked<::QData/*63:0*/, 1> &out, const ::VlUnpacked<::QData/*63:0*/, 1> &in);

bool Vtop_accelerator___024root___eval_act(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_act\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    {
        // Inlined CFunc: _eval_triggers_vec__act
        vlSelfRef.__VactTriggered[0U] = (::QData)((::IData)(
                                                            ((::IData)(vlSelfRef.__VprimaryPorts.clk) 
                                                             & (~ (::IData)(vlSelfRef.__Vtrigprevexpr___TOP__clk__1)))));
        vlSelfRef.__Vtrigprevexpr___TOP__clk__1 = vlSelfRef.__VprimaryPorts.clk;
    }
#ifdef VL_DEBUG
    if (VL_UNLIKELY(vlSymsp->_vm_contextp__->debug())) {
        Vtop_accelerator___024root___dump_triggers__act(vlSelfRef.__VactTriggered, "act"s);
    }
#endif
    Vtop_accelerator___024root___trigger_orInto__act_vec_vec(vlSelfRef.__VnbaTriggered, vlSelfRef.__VactTriggered);
    return (0U);
}

bool Vtop_accelerator___024root___eval_inact(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_inact\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    return (0U);
}

bool Vtop_accelerator___024root___trigger_anySet__act(const ::VlUnpacked<::QData/*63:0*/, 1> &in);
void Vtop_accelerator___024root___nba_sequent__TOP__0(Vtop_accelerator___024root* vlSelf);
void Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0(Vtop_accelerator_mac_pe* vlSelf);
void Vtop_accelerator___024root___trigger_clear__act(::VlUnpacked<::QData/*63:0*/, 1> &out);

bool Vtop_accelerator___024root___eval_nba(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_nba\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Locals
    ::CData/*0:0*/ __VnbaExecute;
    // Body
    __VnbaExecute = Vtop_accelerator___024root___trigger_anySet__act(vlSelfRef.__VnbaTriggered);
    if (__VnbaExecute) {
        {
            // Inlined CFunc: _eval_body__nba
            if ((((1ULL & vlSelfRef.__VnbaTriggered[0U])) != 0ULL)) {
                Vtop_accelerator___024root___nba_sequent__TOP__0(vlSelf);
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
                {
                    // Inlined CFunc: _nba_sequent__TOP__1
                    if (vlSelfRef.__VprimaryPorts.reset) {
                        vlSelfRef.top_accelerator__DOT__mac_en = 0U;
                        vlSelfRef.top_accelerator__DOT__mac_clear_acc = 0U;
                    } else {
                        vlSelfRef.top_accelerator__DOT__mac_en = 0U;
                        vlSelfRef.top_accelerator__DOT__mac_clear_acc = 0U;
                        if ((1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                                      >> 3U)))) {
                            if ((4U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                                if ((1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                                              >> 1U)))) {
                                    if ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                                        vlSelfRef.top_accelerator__DOT__mac_en = 1U;
                                        vlSelfRef.top_accelerator__DOT__mac_clear_acc 
                                            = (0U == (::IData)(vlSelfRef.top_accelerator__DOT__exec_col));
                                    }
                                }
                            }
                        }
                    }
                    vlSelfRef.top_accelerator__DOT__exec_col 
                        = vlSelfRef.__Vdly__top_accelerator__DOT__exec_col_5;
                    vlSelfRef.top_accelerator__DOT__state 
                        = vlSelfRef.__Vdly__top_accelerator__DOT__state_4;
                    vlSelfRef.__Vdfg_Regularize_624 
                        = (1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                                    >> 2U)));
                    vlSelfRef.__Vdfg_Regularize_625 
                        = (1U & (~ (::IData)(vlSelfRef.top_accelerator__DOT__state)));
                    vlSelfRef.__Vdfg_Regularize_629 
                        = (::IData)((2U == (7U & (::IData)(vlSelfRef.top_accelerator__DOT__state))));
                    vlSelfRef.__VprimaryPorts.cmd_ready 
                        = ((~ (::IData)(vlSelfRef.top_accelerator__DOT__error_set)) 
                           & ((0U == (::IData)(vlSelfRef.top_accelerator__DOT__state)) 
                              | (1U == (::IData)(vlSelfRef.top_accelerator__DOT__state))));
                    vlSelfRef.__Vdfg_Regularize_628 
                        = ((3U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
                            ? 0x0dU : (::IData)(vlSelfRef.top_accelerator__DOT__state));
                    vlSelfRef.top_accelerator__DOT__spad_we 
                        = (::IData)((((2U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                                      & (::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)) 
                                     & (8U != (::IData)(vlSelfRef.top_accelerator__DOT__state))));
                    vlSelfRef.top_accelerator__DOT__spad_addr 
                        = (0x000003ffU & ((8U == (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                           ? vlSelfRef.__VprimaryPorts.cmd_rs1
                                           : ((::IData)(vlSelfRef.top_accelerator__DOT__dma_spad_addr) 
                                              & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_632))))));
                }
            }
        }
        Vtop_accelerator___024root___trigger_clear__act(vlSelfRef.__VnbaTriggered);
    }
    return (__VnbaExecute);
}

bool Vtop_accelerator___024root___eval_obs(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_obs\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    return (0U);
}

bool Vtop_accelerator___024root___eval_react(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_react\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    return (0U);
}

void Vtop_accelerator___024root___eval_postponed(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_postponed\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
}

bool Vtop_accelerator___024root___trigger_anySet__ico(const ::VlUnpacked<::QData/*63:0*/, 2> &in) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___trigger_anySet__ico\n"); );
    // Locals
    ::IData/*31:0*/ n;
    // Body
    n = 0U;
    do {
        if (in[n]) {
            return (1U);
        }
        n = ((::IData)(1U) + n);
    } while ((2U > n));
    return (0U);
}

bool Vtop_accelerator___024root___trigger_anySet__act(const ::VlUnpacked<::QData/*63:0*/, 1> &in) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___trigger_anySet__act\n"); );
    // Locals
    ::IData/*31:0*/ n;
    // Body
    n = 0U;
    do {
        if (in[n]) {
            return (1U);
        }
        n = ((::IData)(1U) + n);
    } while ((1U > n));
    return (0U);
}

extern const ::VlWide<128>/*4095:0*/ Vtop_accelerator__ConstPool__CONST_1;

void Vtop_accelerator___024root___nba_sequent__TOP__0(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___nba_sequent__TOP__0\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Locals
    ::QData/*32:0*/ top_accelerator__DOT__pp_inst__DOT__add_wide;
    top_accelerator__DOT__pp_inst__DOT__add_wide = 0;
    ::IData/*31:0*/ __Vdfg_Regularize_633;
    __Vdfg_Regularize_633 = 0;
    ::SData/*15:0*/ __Vdly__top_accelerator__DOT__dma_words_remaining_1;
    __Vdly__top_accelerator__DOT__dma_words_remaining_1 = 0;
    ::SData/*15:0*/ __Vdly__top_accelerator__DOT__dma_spad_addr_2;
    __Vdly__top_accelerator__DOT__dma_spad_addr_2 = 0;
    ::IData/*31:0*/ __Vdly__top_accelerator__DOT__dma_mem_addr_3;
    __Vdly__top_accelerator__DOT__dma_mem_addr_3 = 0;
    ::CData/*1:0*/ __Vdly__top_accelerator__DOT__pp_col_6;
    __Vdly__top_accelerator__DOT__pp_col_6 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__cfg_reg_22;
    __Vdly_Set__top_accelerator__DOT__cfg_reg_22 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__bias_reg_23;
    __Vdly_Set__top_accelerator__DOT__bias_reg_23 = 0;
    ::IData/*31:0*/ __Vdly_Val__top_accelerator__DOT__bias_reg_24;
    __Vdly_Val__top_accelerator__DOT__bias_reg_24 = 0;
    ::CData/*1:0*/ __Vdly_Dim0__top_accelerator__DOT__bias_reg_25;
    __Vdly_Dim0__top_accelerator__DOT__bias_reg_25 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__bias_reg_26;
    __Vdly_Set__top_accelerator__DOT__bias_reg_26 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__out_buf_27;
    __Vdly_Set__top_accelerator__DOT__out_buf_27 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__cfg_reg_28;
    __Vdly_Set__top_accelerator__DOT__cfg_reg_28 = 0;
    ::IData/*31:0*/ __Vdly_Val__top_accelerator__DOT__cfg_reg_29;
    __Vdly_Val__top_accelerator__DOT__cfg_reg_29 = 0;
    ::CData/*3:0*/ __Vdly_Dim0__top_accelerator__DOT__cfg_reg_30;
    __Vdly_Dim0__top_accelerator__DOT__cfg_reg_30 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__cfg_reg_31;
    __Vdly_Set__top_accelerator__DOT__cfg_reg_31 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__out_buf_32;
    __Vdly_Set__top_accelerator__DOT__out_buf_32 = 0;
    ::CData/*7:0*/ __Vdly_Val__top_accelerator__DOT__out_buf_33;
    __Vdly_Val__top_accelerator__DOT__out_buf_33 = 0;
    ::CData/*1:0*/ __Vdly_Dim0__top_accelerator__DOT__out_buf_34;
    __Vdly_Dim0__top_accelerator__DOT__out_buf_34 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__out_buf_35;
    __Vdly_Set__top_accelerator__DOT__out_buf_35 = 0;
    ::CData/*7:0*/ __Vdly_Val__top_accelerator__DOT__out_buf_36;
    __Vdly_Val__top_accelerator__DOT__out_buf_36 = 0;
    ::CData/*1:0*/ __Vdly_Dim0__top_accelerator__DOT__out_buf_37;
    __Vdly_Dim0__top_accelerator__DOT__out_buf_37 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__out_buf_38;
    __Vdly_Set__top_accelerator__DOT__out_buf_38 = 0;
    ::CData/*7:0*/ __Vdly_Val__top_accelerator__DOT__out_buf_39;
    __Vdly_Val__top_accelerator__DOT__out_buf_39 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__out_buf_40;
    __Vdly_Set__top_accelerator__DOT__out_buf_40 = 0;
    ::IData/*31:0*/ __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank1_41;
    __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank1_41 = 0;
    ::SData/*8:0*/ __Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank1_42;
    __Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank1_42 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank1_43;
    __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank1_43 = 0;
    ::IData/*31:0*/ __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank0_44;
    __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank0_44 = 0;
    ::SData/*8:0*/ __Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank0_45;
    __Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank0_45 = 0;
    ::CData/*0:0*/ __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank0_46;
    __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank0_46 = 0;
    ::VlWide<4>/*127:0*/ __Vtemp_2;
    // Body
    __Vdly_Set__top_accelerator__DOT__cfg_reg_22 = 0U;
    __Vdly_Set__top_accelerator__DOT__out_buf_27 = 0U;
    __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank1_43 = 0U;
    __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank0_46 = 0U;
    __Vdly__top_accelerator__DOT__pp_col_6 = vlSelfRef.top_accelerator__DOT__pp_col;
    vlSelfRef.__Vdly__top_accelerator__DOT__exec_col_5 
        = vlSelfRef.top_accelerator__DOT__exec_col;
    __Vdly_Set__top_accelerator__DOT__bias_reg_23 = 0U;
    __Vdly_Set__top_accelerator__DOT__bias_reg_26 = 0U;
    __Vdly_Set__top_accelerator__DOT__cfg_reg_28 = 0U;
    __Vdly_Set__top_accelerator__DOT__cfg_reg_31 = 0U;
    __Vdly__top_accelerator__DOT__dma_words_remaining_1 
        = vlSelfRef.top_accelerator__DOT__dma_words_remaining;
    __Vdly__top_accelerator__DOT__dma_mem_addr_3 = vlSelfRef.top_accelerator__DOT__dma_mem_addr;
    __Vdly__top_accelerator__DOT__dma_spad_addr_2 = vlSelfRef.top_accelerator__DOT__dma_spad_addr;
    vlSelfRef.__Vdly__top_accelerator__DOT__state_4 
        = vlSelfRef.top_accelerator__DOT__state;
    __Vdly_Set__top_accelerator__DOT__out_buf_32 = 0U;
    __Vdly_Set__top_accelerator__DOT__out_buf_35 = 0U;
    __Vdly_Set__top_accelerator__DOT__out_buf_38 = 0U;
    __Vdly_Set__top_accelerator__DOT__out_buf_40 = 0U;
    if (vlSelfRef.__VprimaryPorts.reset) {
        __Vdly_Set__top_accelerator__DOT__cfg_reg_22 = 1U;
        __Vdly_Set__top_accelerator__DOT__out_buf_27 = 1U;
        __Vdly__top_accelerator__DOT__pp_col_6 = 0U;
        vlSelfRef.__Vdly__top_accelerator__DOT__exec_col_5 = 0U;
        __Vdly_Set__top_accelerator__DOT__bias_reg_23 = 1U;
        __Vdly_Set__top_accelerator__DOT__cfg_reg_28 = 1U;
        __Vdly__top_accelerator__DOT__dma_words_remaining_1 = 0U;
        __Vdly__top_accelerator__DOT__dma_mem_addr_3 = 0U;
        __Vdly__top_accelerator__DOT__dma_spad_addr_2 = 0U;
        vlSelfRef.top_accelerator__DOT__dma_state = 0U;
        vlSelfRef.__Vdly__top_accelerator__DOT__state_4 = 0U;
        __Vdly_Set__top_accelerator__DOT__out_buf_32 = 1U;
        vlSelfRef.__VprimaryPorts.resp_rd = 0U;
        vlSelfRef.top_accelerator__DOT__pp_shift = 0U;
        vlSelfRef.top_accelerator__DOT__pp_bias = 0U;
        vlSelfRef.__VprimaryPorts.resp_data = 0U;
        vlSelfRef.top_accelerator__DOT__pp_acc = 0U;
        vlSelfRef.top_accelerator__DOT__spad_inst__DOT__rdata = 0U;
        vlSelfRef.top_accelerator__DOT__pending_pp = 0U;
        vlSelfRef.top_accelerator__DOT__pp_inst__DOT__out = 0U;
        vlSelfRef.top_accelerator__DOT__dly_pp_col = 0U;
        vlSelfRef.top_accelerator__DOT__pp_en = 0U;
        vlSelfRef.top_accelerator__DOT__cap_col = 0U;
    } else {
        if ((((::IData)(vlSelfRef.__VprimaryPorts.cmd_valid) 
              & (::IData)(vlSelfRef.__VprimaryPorts.cmd_ready)) 
             & (5U == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)))) {
            if ((4U > vlSelfRef.__VprimaryPorts.cmd_rs1)) {
                __Vdly_Val__top_accelerator__DOT__bias_reg_24 
                    = vlSelfRef.__VprimaryPorts.cmd_rs2;
                __Vdly_Dim0__top_accelerator__DOT__bias_reg_25 
                    = (3U & vlSelfRef.__VprimaryPorts.cmd_rs1);
                __Vdly_Set__top_accelerator__DOT__bias_reg_26 = 1U;
            }
        }
        if ((((::IData)(vlSelfRef.__VprimaryPorts.cmd_valid) 
              & (::IData)(vlSelfRef.__VprimaryPorts.cmd_ready)) 
             & (0U == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)))) {
            if ((0x00000010U > vlSelfRef.__VprimaryPorts.cmd_rs1)) {
                __Vdly_Val__top_accelerator__DOT__cfg_reg_29 
                    = vlSelfRef.__VprimaryPorts.cmd_rs2;
                __Vdly_Dim0__top_accelerator__DOT__cfg_reg_30 
                    = (0x0000000fU & vlSelfRef.__VprimaryPorts.cmd_rs1);
                __Vdly_Set__top_accelerator__DOT__cfg_reg_31 = 1U;
            }
        }
        if ((((::IData)(vlSelfRef.__VprimaryPorts.cmd_valid) 
              & (::IData)(vlSelfRef.__VprimaryPorts.cmd_ready)) 
             & ((1U == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)) 
                | (2U == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))))) {
            __Vdly__top_accelerator__DOT__dma_words_remaining_1 
                = (vlSelfRef.__VprimaryPorts.cmd_rs2 
                   >> 0x10U);
            __Vdly__top_accelerator__DOT__dma_mem_addr_3 
                = vlSelfRef.__VprimaryPorts.cmd_rs1;
            __Vdly__top_accelerator__DOT__dma_spad_addr_2 
                = (0x0000ffffU & vlSelfRef.__VprimaryPorts.cmd_rs2);
        } else if ((1U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))) {
            if (vlSelfRef.__VprimaryPorts.mem_req_ready) {
                __Vdly__top_accelerator__DOT__dma_words_remaining_1 
                    = (0x0000ffffU & ((::IData)(vlSelfRef.top_accelerator__DOT__dma_words_remaining) 
                                      - (::IData)(1U)));
                __Vdly__top_accelerator__DOT__dma_mem_addr_3 
                    = ((::IData)(4U) + vlSelfRef.top_accelerator__DOT__dma_mem_addr);
                __Vdly__top_accelerator__DOT__dma_spad_addr_2 
                    = (0x0000ffffU & ((::IData)(1U) 
                                      + (::IData)(vlSelfRef.top_accelerator__DOT__dma_spad_addr)));
            }
        }
        vlSelfRef.top_accelerator__DOT__dma_state = 
            (((2U & (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
               ? (((::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)
                    ? ((1U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_words_remaining))
                        ? 3U : 1U) : (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                  & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_626))))
               : ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
                   ? ((::IData)(vlSelfRef.__VprimaryPorts.mem_req_ready)
                       ? 2U : (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
                   : (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))) 
             & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_623))));
        if ((8U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
            vlSelfRef.__Vdly__top_accelerator__DOT__state_4 
                = (0x0000000fU & (((2U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                    ? 0x0dU : (0x0dU 
                                               & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_625))))) 
                                  & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_624)))));
            if ((1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                          >> 2U)))) {
                if ((1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                              >> 1U)))) {
                    if ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                        __Vdly_Val__top_accelerator__DOT__out_buf_36 
                            = (0x000000ffU & vlSelfRef.top_accelerator__DOT__spad_inst__DOT__rdata);
                        __Vdly_Dim0__top_accelerator__DOT__out_buf_37 
                            = (3U & vlSelfRef.__VprimaryPorts.cmd_rs1);
                        __Vdly_Set__top_accelerator__DOT__out_buf_38 = 1U;
                    }
                }
            }
            vlSelfRef.__VprimaryPorts.resp_data = (
                                                   (((- (::IData)(
                                                                  (1U 
                                                                   & (vlSelfRef.top_accelerator__DOT__out_buf
                                                                      [
                                                                      (3U 
                                                                       & vlSelfRef.__VprimaryPorts.cmd_rs1)] 
                                                                      >> 7U)))) 
                                                     << 8U) 
                                                    | vlSelfRef.top_accelerator__DOT__out_buf
                                                    [
                                                    (3U 
                                                     & vlSelfRef.__VprimaryPorts.cmd_rs1)]) 
                                                   & (- (::IData)(
                                                                  (1U 
                                                                   & (~ 
                                                                      (0U 
                                                                       != 
                                                                       (7U 
                                                                        & (::IData)(vlSelfRef.top_accelerator__DOT__state))))))));
        } else {
            if ((4U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                if ((2U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                    if ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                        vlSelfRef.__Vdly__top_accelerator__DOT__state_4 
                            = (0x0000000fU & 0x0dU);
                        if (vlSelfRef.top_accelerator__DOT__pending_pp) {
                            __Vdly_Val__top_accelerator__DOT__out_buf_39 
                                = vlSelfRef.top_accelerator__DOT__pp_inst__DOT__out;
                            __Vdly_Set__top_accelerator__DOT__out_buf_40 = 1U;
                        }
                    } else {
                        vlSelfRef.__Vdly__top_accelerator__DOT__state_4 
                            = (0x0000000fU & ((3U == (::IData)(vlSelfRef.top_accelerator__DOT__pp_col))
                                               ? 7U
                                               : 6U));
                    }
                } else {
                    vlSelfRef.__Vdly__top_accelerator__DOT__state_4 
                        = (0x0000000fU & ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                           ? (((::IData)(vlSelfRef.top_accelerator__DOT__exec_col) 
                                               == (3U 
                                                   & (vlSelfRef.top_accelerator__DOT__cfg_reg[3U] 
                                                      - (::IData)(1U))))
                                               ? 6U
                                               : 5U)
                                           : (::IData)(vlSelfRef.__Vdfg_Regularize_628)));
                }
            } else {
                vlSelfRef.__Vdly__top_accelerator__DOT__state_4 
                    = (0x0000000fU & ((2U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                       ? ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                           ? (::IData)(vlSelfRef.__Vdfg_Regularize_628)
                                           : 0x0dU)
                                       : ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                           ? ((::IData)(vlSelfRef.top_accelerator__DOT__error_set)
                                               ? 0x0cU
                                               : Vtop_accelerator__ConstPool__CONST_1
                                              [(0x07ffffffU 
                                                & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))])
                                           : (((::IData)(vlSelfRef.__VprimaryPorts.cmd_valid) 
                                               & (::IData)(vlSelfRef.__VprimaryPorts.cmd_ready))
                                               ? 1U
                                               : (::IData)(vlSelfRef.top_accelerator__DOT__state)))));
            }
            vlSelfRef.__VprimaryPorts.resp_data = ((::IData)(vlSelfRef.__Vdfg_Regularize_629)
                                                    ? vlSelfRef.top_accelerator__DOT__cfg_reg
                                                   [
                                                   (0x0000000fU 
                                                    & vlSelfRef.__VprimaryPorts.cmd_rs1)]
                                                    : 0U);
        }
        if (vlSelfRef.top_accelerator__DOT__pending_pp) {
            __Vdly_Val__top_accelerator__DOT__out_buf_33 
                = vlSelfRef.top_accelerator__DOT__pp_inst__DOT__out;
            __Vdly_Dim0__top_accelerator__DOT__out_buf_34 
                = vlSelfRef.top_accelerator__DOT__dly_pp_col;
            __Vdly_Set__top_accelerator__DOT__out_buf_35 = 1U;
        }
        vlSelfRef.__VprimaryPorts.resp_rd = vlSelfRef.__VprimaryPorts.cmd_rd;
        vlSelfRef.top_accelerator__DOT__spad_inst__DOT__rdata 
            = ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__spad_addr))
                ? vlSelfRef.top_accelerator__DOT__spad_inst__DOT__bank1
               [(0x000001ffU & ((::IData)(vlSelfRef.top_accelerator__DOT__spad_addr) 
                                >> 1U))] : vlSelfRef.top_accelerator__DOT__spad_inst__DOT__bank0
               [(0x000001ffU & ((::IData)(vlSelfRef.top_accelerator__DOT__spad_addr) 
                                >> 1U))]);
        if (vlSelfRef.top_accelerator__DOT__pp_en) {
            vlSelfRef.top_accelerator__DOT__pp_inst__DOT__out 
                = (VL_LTS_III(32, 0x0000007fU, vlSelfRef.__Vdfg_Regularize_634)
                    ? 0x0000007fU : (0x000000ffU & vlSelfRef.__Vdfg_Regularize_634));
        }
        vlSelfRef.top_accelerator__DOT__dly_pp_col 
            = vlSelfRef.top_accelerator__DOT__cap_col;
        vlSelfRef.top_accelerator__DOT__pp_en = 0U;
        if ((1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                      >> 3U)))) {
            if ((4U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                if ((2U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                    __Vdly__top_accelerator__DOT__pp_col_6 
                        = ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                            ? 0U : ((3U == (::IData)(vlSelfRef.top_accelerator__DOT__pp_col))
                                     ? 0U : (3U & ((::IData)(1U) 
                                                   + (::IData)(vlSelfRef.top_accelerator__DOT__pp_col)))));
                    if ((1U & (~ (::IData)(vlSelfRef.top_accelerator__DOT__state)))) {
                        vlSelfRef.top_accelerator__DOT__pp_shift 
                            = (0x000000ffU & vlSelfRef.top_accelerator__DOT__cfg_reg[5U]);
                        vlSelfRef.top_accelerator__DOT__pp_bias 
                            = vlSelfRef.top_accelerator__DOT__bias_reg
                            [vlSelfRef.top_accelerator__DOT__pp_col];
                        __Vtemp_2[0U] = (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                         + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                            + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                               + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc)));
                        __Vtemp_2[1U] = (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                         + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                            + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                               + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc)));
                        __Vtemp_2[2U] = (::IData)((
                                                   ((::QData)((::IData)(
                                                                        (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                                         + 
                                                                         (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                                          + 
                                                                          (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                                           + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc))))) 
                                                    << 0x00000020U) 
                                                   | (::QData)((::IData)(
                                                                         (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                                          + 
                                                                          (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                                           + 
                                                                           (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                                            + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc)))))));
                        __Vtemp_2[3U] = (::IData)((
                                                   (((::QData)((::IData)(
                                                                         (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                                          + 
                                                                          (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                                           + 
                                                                           (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                                            + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc))))) 
                                                     << 0x00000020U) 
                                                    | (::QData)((::IData)(
                                                                          (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                                           + 
                                                                           (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                                            + 
                                                                            (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                                             + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc)))))) 
                                                   >> 0x00000020U));
                        vlSelfRef.top_accelerator__DOT__pp_acc 
                            = __Vtemp_2[(3U & (::IData)(vlSelfRef.top_accelerator__DOT__pp_col))];
                        vlSelfRef.top_accelerator__DOT__pp_en = 1U;
                        vlSelfRef.top_accelerator__DOT__cap_col 
                            = vlSelfRef.top_accelerator__DOT__pp_col;
                        vlSelfRef.top_accelerator__DOT__pending_pp = 1U;
                    } else {
                        vlSelfRef.top_accelerator__DOT__pending_pp = 0U;
                    }
                }
                if ((1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                              >> 1U)))) {
                    if ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__state))) {
                        vlSelfRef.__Vdly__top_accelerator__DOT__exec_col_5 
                            = (((::IData)(vlSelfRef.top_accelerator__DOT__exec_col) 
                                == (3U & (vlSelfRef.top_accelerator__DOT__cfg_reg[3U] 
                                          - (::IData)(1U))))
                                ? 0U : (3U & ((::IData)(1U) 
                                              + (::IData)(vlSelfRef.top_accelerator__DOT__exec_col))));
                    }
                }
            }
        }
    }
    if ((1U & (~ (::IData)(vlSelfRef.__VprimaryPorts.reset)))) {
        if (vlSelfRef.top_accelerator__DOT__spad_we) {
            if ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__spad_addr))) {
                __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank1_41 
                    = vlSelfRef.top_accelerator__DOT__spad_wdata;
                __Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank1_42 
                    = (0x000001ffU & ((::IData)(vlSelfRef.top_accelerator__DOT__spad_addr) 
                                      >> 1U));
                __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank1_43 = 1U;
            }
            if ((1U & (~ (::IData)(vlSelfRef.top_accelerator__DOT__spad_addr)))) {
                __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank0_44 
                    = vlSelfRef.top_accelerator__DOT__spad_wdata;
                __Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank0_45 
                    = (0x000001ffU & ((::IData)(vlSelfRef.top_accelerator__DOT__spad_addr) 
                                      >> 1U));
                __Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank0_46 = 1U;
            }
        }
    }
    vlSelfRef.__VprimaryPorts.resp_valid = ((1U & (~ (::IData)(vlSelfRef.__VprimaryPorts.reset))) 
                                            && (1U 
                                                & ((8U 
                                                    & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                    ? 
                                                   ((~ 
                                                     ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                                                      >> 2U)) 
                                                    & (::IData)(
                                                                (1U 
                                                                 != 
                                                                 (3U 
                                                                  & (::IData)(vlSelfRef.top_accelerator__DOT__state)))))
                                                    : (::IData)(vlSelfRef.__Vdfg_Regularize_629))));
    vlSelfRef.top_accelerator__DOT__dma_mem_addr = __Vdly__top_accelerator__DOT__dma_mem_addr_3;
    vlSelfRef.top_accelerator__DOT__dma_spad_addr = __Vdly__top_accelerator__DOT__dma_spad_addr_2;
    vlSelfRef.top_accelerator__DOT__dma_words_remaining 
        = __Vdly__top_accelerator__DOT__dma_words_remaining_1;
    if (__Vdly_Set__top_accelerator__DOT__bias_reg_23) {
        vlSelfRef.top_accelerator__DOT__bias_reg[0U] = 0U;
        vlSelfRef.top_accelerator__DOT__bias_reg[1U] = 0U;
        vlSelfRef.top_accelerator__DOT__bias_reg[2U] = 0U;
        vlSelfRef.top_accelerator__DOT__bias_reg[3U] = 0U;
    }
    if (__Vdly_Set__top_accelerator__DOT__bias_reg_26) {
        vlSelfRef.top_accelerator__DOT__bias_reg[__Vdly_Dim0__top_accelerator__DOT__bias_reg_25] 
            = __Vdly_Val__top_accelerator__DOT__bias_reg_24;
    }
    if (__Vdly_Set__top_accelerator__DOT__cfg_reg_22) {
        vlSelfRef.top_accelerator__DOT__cfg_reg[0U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[1U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[2U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[3U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[4U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[5U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[6U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[7U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[8U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[9U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[10U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[11U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[12U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[13U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[14U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[15U] = 0U;
    }
    if (__Vdly_Set__top_accelerator__DOT__cfg_reg_28) {
        vlSelfRef.top_accelerator__DOT__cfg_reg[0U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[1U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[2U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[3U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[4U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[5U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[6U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[7U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[8U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[9U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[10U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[11U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[12U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[13U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[14U] = 0U;
        vlSelfRef.top_accelerator__DOT__cfg_reg[15U] = 0U;
    }
    if (__Vdly_Set__top_accelerator__DOT__cfg_reg_31) {
        vlSelfRef.top_accelerator__DOT__cfg_reg[__Vdly_Dim0__top_accelerator__DOT__cfg_reg_30] 
            = __Vdly_Val__top_accelerator__DOT__cfg_reg_29;
    }
    if (__Vdly_Set__top_accelerator__DOT__out_buf_27) {
        vlSelfRef.top_accelerator__DOT__out_buf[0U] = 0U;
        vlSelfRef.top_accelerator__DOT__out_buf[1U] = 0U;
        vlSelfRef.top_accelerator__DOT__out_buf[2U] = 0U;
        vlSelfRef.top_accelerator__DOT__out_buf[3U] = 0U;
    }
    if (__Vdly_Set__top_accelerator__DOT__out_buf_32) {
        vlSelfRef.top_accelerator__DOT__out_buf[0U] = 0U;
        vlSelfRef.top_accelerator__DOT__out_buf[1U] = 0U;
        vlSelfRef.top_accelerator__DOT__out_buf[2U] = 0U;
        vlSelfRef.top_accelerator__DOT__out_buf[3U] = 0U;
    }
    if (__Vdly_Set__top_accelerator__DOT__out_buf_35) {
        vlSelfRef.top_accelerator__DOT__out_buf[__Vdly_Dim0__top_accelerator__DOT__out_buf_34] 
            = __Vdly_Val__top_accelerator__DOT__out_buf_33;
    }
    if (__Vdly_Set__top_accelerator__DOT__out_buf_38) {
        vlSelfRef.top_accelerator__DOT__out_buf[__Vdly_Dim0__top_accelerator__DOT__out_buf_37] 
            = __Vdly_Val__top_accelerator__DOT__out_buf_36;
    }
    if (__Vdly_Set__top_accelerator__DOT__out_buf_40) {
        vlSelfRef.top_accelerator__DOT__out_buf[3U] 
            = __Vdly_Val__top_accelerator__DOT__out_buf_39;
    }
    vlSelfRef.__Vdfg_Regularize_623 = (1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__dma_state) 
                                                >> 2U)));
    vlSelfRef.__Vdfg_Regularize_626 = (1U & (~ (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)));
    vlSelfRef.__VprimaryPorts.mem_req_valid = (::IData)(
                                                        (1U 
                                                         == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)));
    vlSelfRef.__Vdfg_Regularize_632 = (::IData)(((2U 
                                                  == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                                                 & (::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)));
    top_accelerator__DOT__pp_inst__DOT__add_wide = 
        (0x00000001ffffffffULL & ((((::QData)((::IData)(
                                                        (vlSelfRef.top_accelerator__DOT__pp_acc 
                                                         >> 0x0000001fU))) 
                                    << 0x00000020U) 
                                   | (::QData)((::IData)(vlSelfRef.top_accelerator__DOT__pp_acc))) 
                                  + (((::QData)((::IData)(
                                                          (vlSelfRef.top_accelerator__DOT__pp_bias 
                                                           >> 0x0000001fU))) 
                                      << 0x00000020U) 
                                     | (::QData)((::IData)(vlSelfRef.top_accelerator__DOT__pp_bias)))));
    vlSelfRef.__VprimaryPorts.mem_req_addr = (vlSelfRef.top_accelerator__DOT__dma_mem_addr 
                                              & (- (::IData)((::IData)(vlSelfRef.__VprimaryPorts.mem_req_valid))));
    vlSelfRef.top_accelerator__DOT__spad_wdata = (vlSelfRef.__VprimaryPorts.mem_resp_rdata 
                                                  & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_632))));
    if (__Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank1_43) {
        vlSelfRef.top_accelerator__DOT__spad_inst__DOT__bank1[__Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank1_42] 
            = __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank1_41;
    }
    if (__Vdly_Set__top_accelerator__DOT__spad_inst__DOT__bank0_46) {
        vlSelfRef.top_accelerator__DOT__spad_inst__DOT__bank0[__Vdly_Dim0__top_accelerator__DOT__spad_inst__DOT__bank0_45] 
            = __Vdly_Val__top_accelerator__DOT__spad_inst__DOT__bank0_44;
    }
    __Vdfg_Regularize_633 = VL_SHIFTRS_III(32,32,8, 
                                           (VL_GTS_IQQ(33, 0x0000000180000000ULL, top_accelerator__DOT__pp_inst__DOT__add_wide)
                                             ? 0x80000000U
                                             : (VL_LTS_IQQ(33, 0x000000007fffffffULL, top_accelerator__DOT__pp_inst__DOT__add_wide)
                                                 ? 0x7fffffffU
                                                 : (::IData)(top_accelerator__DOT__pp_inst__DOT__add_wide))), (::IData)(vlSelfRef.top_accelerator__DOT__pp_shift));
    vlSelfRef.__Vdfg_Regularize_634 = (__Vdfg_Regularize_633 
                                       & (- (::IData)(
                                                      VL_LTES_III(32, 0U, __Vdfg_Regularize_633))));
    vlSelfRef.top_accelerator__DOT__pp_col = __Vdly__top_accelerator__DOT__pp_col_6;
}

void Vtop_accelerator___024root___trigger_orInto__act_vec_vec(::VlUnpacked<::QData/*63:0*/, 1> &out, const ::VlUnpacked<::QData/*63:0*/, 1> &in) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___trigger_orInto__act_vec_vec\n"); );
    // Locals
    ::IData/*31:0*/ n;
    // Body
    n = 0U;
    do {
        out[n] = (out[n] | in[n]);
        n = ((::IData)(1U) + n);
    } while ((0U >= n));
}

void Vtop_accelerator___024root___trigger_clear__act(::VlUnpacked<::QData/*63:0*/, 1> &out) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___trigger_clear__act\n"); );
    // Locals
    ::IData/*31:0*/ n;
    // Body
    n = 0U;
    do {
        out[n] = 0ULL;
        n = ((::IData)(1U) + n);
    } while ((1U > n));
}

#ifdef VL_DEBUG
void Vtop_accelerator___024root___eval_debug_assertions(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_debug_assertions\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.clk 
                      & 0xfeU)))) {
        Verilated::overWidthError("clk");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.reset 
                      & 0xfeU)))) {
        Verilated::overWidthError("reset");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.cmd_valid 
                      & 0xfeU)))) {
        Verilated::overWidthError("cmd_valid");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.cmd_opcode 
                      & 0x80U)))) {
        Verilated::overWidthError("cmd_opcode");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.cmd_funct7 
                      & 0x80U)))) {
        Verilated::overWidthError("cmd_funct7");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.cmd_funct3 
                      & 0xf8U)))) {
        Verilated::overWidthError("cmd_funct3");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.cmd_rd 
                      & 0xe0U)))) {
        Verilated::overWidthError("cmd_rd");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.resp_ready 
                      & 0xfeU)))) {
        Verilated::overWidthError("resp_ready");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.mem_req_ready 
                      & 0xfeU)))) {
        Verilated::overWidthError("mem_req_ready");
    }
    if (VL_UNLIKELY(((vlSelfRef.__VprimaryPorts.mem_resp_valid 
                      & 0xfeU)))) {
        Verilated::overWidthError("mem_resp_valid");
    }
}
#endif  // VL_DEBUG
