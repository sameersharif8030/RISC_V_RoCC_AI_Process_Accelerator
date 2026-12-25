// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtop_accelerator.h for the primary calling header

#include "Vtop_accelerator__pch.h"

VL_ATTR_COLD void Vtop_accelerator___024root___eval_static(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_static\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    vlSelfRef.__Vtrigprevexpr___TOP__clk__0 = vlSelfRef.__VprimaryPorts.clk;
    vlSelfRef.__Vtrigprevexpr___TOP__reset__0 = vlSelfRef.__VprimaryPorts.reset;
    vlSelfRef.__Vtrigprevexpr___TOP__cmd_valid__0 = vlSelfRef.__VprimaryPorts.cmd_valid;
    vlSelfRef.__Vtrigprevexpr___TOP__cmd_opcode__0 
        = vlSelfRef.__VprimaryPorts.cmd_opcode;
    vlSelfRef.__Vtrigprevexpr___TOP__cmd_funct7__0 
        = vlSelfRef.__VprimaryPorts.cmd_funct7;
    vlSelfRef.__Vtrigprevexpr___TOP__cmd_funct3__0 
        = vlSelfRef.__VprimaryPorts.cmd_funct3;
    vlSelfRef.__Vtrigprevexpr___TOP__cmd_rs1__0 = vlSelfRef.__VprimaryPorts.cmd_rs1;
    vlSelfRef.__Vtrigprevexpr___TOP__cmd_rs2__0 = vlSelfRef.__VprimaryPorts.cmd_rs2;
    vlSelfRef.__Vtrigprevexpr___TOP__cmd_rd__0 = vlSelfRef.__VprimaryPorts.cmd_rd;
    vlSelfRef.__Vtrigprevexpr___TOP__resp_ready__0 
        = vlSelfRef.__VprimaryPorts.resp_ready;
    vlSelfRef.__Vtrigprevexpr___TOP__mem_req_ready__0 
        = vlSelfRef.__VprimaryPorts.mem_req_ready;
    vlSelfRef.__Vtrigprevexpr___TOP__mem_resp_valid__0 
        = vlSelfRef.__VprimaryPorts.mem_resp_valid;
    vlSelfRef.__Vtrigprevexpr___TOP__mem_resp_rdata__0 
        = vlSelfRef.__VprimaryPorts.mem_resp_rdata;
    vlSelfRef.__Vtrigprevexpr___TOP__clk__1 = vlSelfRef.__VprimaryPorts.clk;
}

VL_ATTR_COLD void Vtop_accelerator___024root___eval_initial(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_initial\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    {
        // Inlined CFunc: _eval_initial__TOP
        vlSelfRef.__VprimaryPorts.mem_req_wen = 0U;
        vlSelfRef.__VprimaryPorts.mem_req_wdata = 0U;
    }
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__stl(const ::VlUnpacked<::QData/*63:0*/, 1> &triggers, const ::std::string &tag);
#endif  // VL_DEBUG
VL_ATTR_COLD bool Vtop_accelerator___024root___trigger_anySet__stl(const ::VlUnpacked<::QData/*63:0*/, 1> &in);
VL_ATTR_COLD void Vtop_accelerator___024root___stl_comb__TOP__0(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0(Vtop_accelerator_mac_pe* vlSelf);

VL_ATTR_COLD bool Vtop_accelerator___024root___eval_stl(Vtop_accelerator___024root* vlSelf, ::CData/*0:0*/ firstIteration) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_stl\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Locals
    ::CData/*0:0*/ __VstlExecute;
    // Body
    vlSelfRef.__VstlTriggered[0U] = ((0xfffffffffffffffeULL 
                                      & vlSelfRef.__VstlTriggered[0U]) 
                                     | (::IData)((::IData)(firstIteration)));
#ifdef VL_DEBUG
    if (VL_UNLIKELY(vlSymsp->_vm_contextp__->debug())) {
        Vtop_accelerator___024root___dump_triggers__stl(vlSelfRef.__VstlTriggered, "stl"s);
    }
#endif
    __VstlExecute = Vtop_accelerator___024root___trigger_anySet__stl(vlSelfRef.__VstlTriggered);
    if (__VstlExecute) {
        {
            // Inlined CFunc: _eval_body__stl
            if ((((1ULL & vlSelfRef.__VstlTriggered[0U])) != 0ULL)) {
                Vtop_accelerator___024root___stl_comb__TOP__0(vlSelf);
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe));
                Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0((&vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe));
            }
        }
    }
    return (__VstlExecute);
}

VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__stl(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_dump_triggers__stl\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
#ifdef VL_DEBUG
    Vtop_accelerator___024root___dump_triggers__stl(vlSelfRef.__VstlTriggered, "stl"s);
#endif
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__ico(const ::VlUnpacked<::QData/*63:0*/, 2> &triggers, const ::std::string &tag);
#endif  // VL_DEBUG

VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__ico(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_dump_triggers__ico\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
#ifdef VL_DEBUG
    Vtop_accelerator___024root___dump_triggers__ico(vlSelfRef.__VicoTriggered, "ico"s);
#endif
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__act(const ::VlUnpacked<::QData/*63:0*/, 1> &triggers, const ::std::string &tag);
#endif  // VL_DEBUG

VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__act(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_dump_triggers__act\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
#ifdef VL_DEBUG
    Vtop_accelerator___024root___dump_triggers__act(vlSelfRef.__VactTriggered, "act"s);
#endif
}

VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__nba(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_dump_triggers__nba\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
#ifdef VL_DEBUG
    Vtop_accelerator___024root___dump_triggers__act(vlSelfRef.__VnbaTriggered, "nba"s);
#endif
}

VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__obs(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_dump_triggers__obs\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
}

VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__react(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_dump_triggers__react\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
}

VL_ATTR_COLD void Vtop_accelerator___024root___eval_final(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___eval_final\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
}

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__stl(const ::VlUnpacked<::QData/*63:0*/, 1> &triggers, const ::std::string &tag) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___dump_triggers__stl\n"); );
    // Body
    if ((1U & (~ (::IData)(Vtop_accelerator___024root___trigger_anySet__stl(triggers))))) {
        VL_DBG_MSGS("         No '" + tag + "' region triggers active\n");
    }
    if ((1U & (::IData)(triggers[0U]))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 0 is active: Internal 'stl' trigger - first iteration\n");
    }
}
#endif  // VL_DEBUG

VL_ATTR_COLD bool Vtop_accelerator___024root___trigger_anySet__stl(const ::VlUnpacked<::QData/*63:0*/, 1> &in) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___trigger_anySet__stl\n"); );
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

VL_ATTR_COLD void Vtop_accelerator___024root___stl_comb__TOP__0(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___stl_comb__TOP__0\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Locals
    ::QData/*32:0*/ top_accelerator__DOT__pp_inst__DOT__add_wide;
    top_accelerator__DOT__pp_inst__DOT__add_wide = 0;
    ::IData/*31:0*/ __Vdfg_Regularize_633;
    __Vdfg_Regularize_633 = 0;
    // Body
    vlSelfRef.__Vdfg_Regularize_623 = (1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__dma_state) 
                                                >> 2U)));
    vlSelfRef.__Vdfg_Regularize_624 = (1U & (~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                                                >> 2U)));
    vlSelfRef.__Vdfg_Regularize_625 = (1U & (~ (::IData)(vlSelfRef.top_accelerator__DOT__state)));
    vlSelfRef.__Vdfg_Regularize_626 = (1U & (~ (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)));
    vlSelfRef.__Vdfg_Regularize_629 = (::IData)((2U 
                                                 == 
                                                 (7U 
                                                  & (::IData)(vlSelfRef.top_accelerator__DOT__state))));
    vlSelfRef.__Vdfg_Regularize_628 = ((3U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
                                        ? 0x0dU : (::IData)(vlSelfRef.top_accelerator__DOT__state));
    vlSelfRef.top_accelerator__DOT__spad_we = (::IData)(
                                                        (((2U 
                                                           == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                                                          & (::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)) 
                                                         & (8U 
                                                            != (::IData)(vlSelfRef.top_accelerator__DOT__state))));
    vlSelfRef.__VprimaryPorts.mem_req_valid = (::IData)(
                                                        (1U 
                                                         == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)));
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
    vlSelfRef.__Vdfg_Regularize_630 = (::IData)((3U 
                                                 == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3)));
    vlSelfRef.__Vdfg_Regularize_631 = (::IData)((6U 
                                                 == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3)));
    vlSelfRef.__Vdfg_Regularize_632 = (::IData)(((2U 
                                                  == (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                                                 & (::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)));
    vlSelfRef.__VprimaryPorts.mem_req_addr = (vlSelfRef.top_accelerator__DOT__dma_mem_addr 
                                              & (- (::IData)((::IData)(vlSelfRef.__VprimaryPorts.mem_req_valid))));
    __Vdfg_Regularize_633 = VL_SHIFTRS_III(32,32,8, 
                                           (VL_GTS_IQQ(33, 0x0000000180000000ULL, top_accelerator__DOT__pp_inst__DOT__add_wide)
                                             ? 0x80000000U
                                             : (VL_LTS_IQQ(33, 0x000000007fffffffULL, top_accelerator__DOT__pp_inst__DOT__add_wide)
                                                 ? 0x7fffffffU
                                                 : (::IData)(top_accelerator__DOT__pp_inst__DOT__add_wide))), (::IData)(vlSelfRef.top_accelerator__DOT__pp_shift));
    vlSelfRef.top_accelerator__DOT__error_set = ((~ (::IData)(
                                                              (((0x0bU 
                                                                 == (::IData)(vlSelfRef.__VprimaryPorts.cmd_opcode)) 
                                                                & (0U 
                                                                   == 
                                                                   (0x78U 
                                                                    & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)))) 
                                                               & ((6U 
                                                                   >= (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)) 
                                                                  & ((4U 
                                                                      & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))
                                                                      ? 
                                                                     ((2U 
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
    vlSelfRef.top_accelerator__DOT__spad_wdata = (vlSelfRef.__VprimaryPorts.mem_resp_rdata 
                                                  & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_632))));
    vlSelfRef.top_accelerator__DOT__spad_addr = (0x000003ffU 
                                                 & ((8U 
                                                     == (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                     ? vlSelfRef.__VprimaryPorts.cmd_rs1
                                                     : 
                                                    ((::IData)(vlSelfRef.top_accelerator__DOT__dma_spad_addr) 
                                                     & (- (::IData)((::IData)(vlSelfRef.__Vdfg_Regularize_632))))));
    vlSelfRef.__Vdfg_Regularize_634 = (__Vdfg_Regularize_633 
                                       & (- (::IData)(
                                                      VL_LTES_III(32, 0U, __Vdfg_Regularize_633))));
    vlSelfRef.__VprimaryPorts.cmd_ready = ((~ (::IData)(vlSelfRef.top_accelerator__DOT__error_set)) 
                                           & ((0U == (::IData)(vlSelfRef.top_accelerator__DOT__state)) 
                                              | (1U 
                                                 == (::IData)(vlSelfRef.top_accelerator__DOT__state))));
}

bool Vtop_accelerator___024root___trigger_anySet__ico(const ::VlUnpacked<::QData/*63:0*/, 2> &in);

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__ico(const ::VlUnpacked<::QData/*63:0*/, 2> &triggers, const ::std::string &tag) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___dump_triggers__ico\n"); );
    // Body
    if ((1U & (~ (::IData)(Vtop_accelerator___024root___trigger_anySet__ico(triggers))))) {
        VL_DBG_MSGS("         No '" + tag + "' region triggers active\n");
    }
    if ((1U & (::IData)(triggers[0U]))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 0 is active: @( clk)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 1U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 1 is active: @( reset)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 2U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 2 is active: @( cmd_valid)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 3U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 3 is active: @( cmd_opcode)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 4U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 4 is active: @( cmd_funct7)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 5U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 5 is active: @( cmd_funct3)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 6U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 6 is active: @( cmd_rs1)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 7U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 7 is active: @( cmd_rs2)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 8U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 8 is active: @( cmd_rd)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 9U)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 9 is active: @( resp_ready)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 0x0000000aU)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 10 is active: @( mem_req_ready)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 0x0000000bU)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 11 is active: @( mem_resp_valid)\n");
    }
    if ((1U & (::IData)((triggers[0U] >> 0x0000000cU)))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 12 is active: @( mem_resp_rdata)\n");
    }
    if ((1U & (::IData)(triggers[1U]))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 64 is active: Internal 'ico' trigger - first iteration\n");
    }
}
#endif  // VL_DEBUG

bool Vtop_accelerator___024root___trigger_anySet__act(const ::VlUnpacked<::QData/*63:0*/, 1> &in);

#ifdef VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___dump_triggers__act(const ::VlUnpacked<::QData/*63:0*/, 1> &triggers, const ::std::string &tag) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___dump_triggers__act\n"); );
    // Body
    if ((1U & (~ (::IData)(Vtop_accelerator___024root___trigger_anySet__act(triggers))))) {
        VL_DBG_MSGS("         No '" + tag + "' region triggers active\n");
    }
    if ((1U & (::IData)(triggers[0U]))) {
        VL_DBG_MSGS("         '" + tag + "' region trigger index 0 is active: @(posedge clk)\n");
    }
}
#endif  // VL_DEBUG

VL_ATTR_COLD void Vtop_accelerator___024root___ctor_var_reset(Vtop_accelerator___024root* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root___ctor_var_reset\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    const uint64_t __VscopeHash = VL_MURMUR64_HASH(vlSelf->vlNamep);
    vlSelf->__VprimaryPorts.clk = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 16707436170211756652ull);
    vlSelf->__VprimaryPorts.reset = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 9928399931838511862ull);
    vlSelf->__VprimaryPorts.cmd_valid = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 15271417814813862642ull);
    vlSelf->__VprimaryPorts.cmd_ready = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 7995897193997220869ull);
    vlSelf->__VprimaryPorts.cmd_opcode = VL_SCOPED_RAND_RESET_I(7, __VscopeHash, 8908182184384887979ull);
    vlSelf->__VprimaryPorts.cmd_funct7 = VL_SCOPED_RAND_RESET_I(7, __VscopeHash, 8749174479797327471ull);
    vlSelf->__VprimaryPorts.cmd_funct3 = VL_SCOPED_RAND_RESET_I(3, __VscopeHash, 13752412146703072006ull);
    vlSelf->__VprimaryPorts.cmd_rs1 = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 5664249891451660684ull);
    vlSelf->__VprimaryPorts.cmd_rs2 = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 7594022909961179050ull);
    vlSelf->__VprimaryPorts.cmd_rd = VL_SCOPED_RAND_RESET_I(5, __VscopeHash, 6971222126794869592ull);
    vlSelf->__VprimaryPorts.resp_valid = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 4735948940430534270ull);
    vlSelf->__VprimaryPorts.resp_ready = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 5253117115727090143ull);
    vlSelf->__VprimaryPorts.resp_rd = VL_SCOPED_RAND_RESET_I(5, __VscopeHash, 11041357879731885754ull);
    vlSelf->__VprimaryPorts.resp_data = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 15368686384628245554ull);
    vlSelf->__VprimaryPorts.mem_req_valid = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 16796970116056786851ull);
    vlSelf->__VprimaryPorts.mem_req_ready = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 1653000016004071877ull);
    vlSelf->__VprimaryPorts.mem_req_addr = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 11075180566457716839ull);
    vlSelf->__VprimaryPorts.mem_req_wen = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 4352335082972923943ull);
    vlSelf->__VprimaryPorts.mem_req_wdata = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 1241366313034495992ull);
    vlSelf->__VprimaryPorts.mem_resp_valid = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 13953970547806985782ull);
    vlSelf->__VprimaryPorts.mem_resp_rdata = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 15375276828361908902ull);
    vlSelf->top_accelerator__DOT__cfg_reg[0] = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 10137946494764408400ull);
    VL_UNPACKED_FILL(vlSelf->top_accelerator__DOT__cfg_reg.data(), sizeof(vlSelf->top_accelerator__DOT__cfg_reg[0]), 16);
    vlSelf->top_accelerator__DOT__bias_reg[0] = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 4768264426982518245ull);
    VL_UNPACKED_FILL(vlSelf->top_accelerator__DOT__bias_reg.data(), sizeof(vlSelf->top_accelerator__DOT__bias_reg[0]), 4);
    vlSelf->top_accelerator__DOT__dma_state = VL_SCOPED_RAND_RESET_I(3, __VscopeHash, 3746429058138928542ull);
    vlSelf->top_accelerator__DOT__dma_words_remaining = VL_SCOPED_RAND_RESET_I(16, __VscopeHash, 6770588825630150399ull);
    vlSelf->top_accelerator__DOT__dma_spad_addr = VL_SCOPED_RAND_RESET_I(16, __VscopeHash, 10792361401296494773ull);
    vlSelf->top_accelerator__DOT__dma_mem_addr = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 7994954389070376300ull);
    vlSelf->top_accelerator__DOT__out_buf[0] = VL_SCOPED_RAND_RESET_I(8, __VscopeHash, 11740555149996550779ull);
    VL_UNPACKED_FILL(vlSelf->top_accelerator__DOT__out_buf.data(), sizeof(vlSelf->top_accelerator__DOT__out_buf[0]), 4);
    vlSelf->top_accelerator__DOT__state = VL_SCOPED_RAND_RESET_I(4, __VscopeHash, 4371326869146970596ull);
    vlSelf->top_accelerator__DOT__mac_en = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 10605508946991168898ull);
    vlSelf->top_accelerator__DOT__mac_clear_acc = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 63678373285695929ull);
    vlSelf->top_accelerator__DOT__pp_acc = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 6238520090063345802ull);
    vlSelf->top_accelerator__DOT__pp_bias = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 5781738686545882758ull);
    vlSelf->top_accelerator__DOT__pp_shift = VL_SCOPED_RAND_RESET_I(8, __VscopeHash, 18417269225313627647ull);
    vlSelf->top_accelerator__DOT__pp_en = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 1198902238226613121ull);
    vlSelf->top_accelerator__DOT__spad_we = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 2352518998756002042ull);
    vlSelf->top_accelerator__DOT__spad_addr = VL_SCOPED_RAND_RESET_I(10, __VscopeHash, 6465070903649475135ull);
    vlSelf->top_accelerator__DOT__spad_wdata = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 8702128659675215088ull);
    vlSelf->top_accelerator__DOT__error_set = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 13207478784615872941ull);
    vlSelf->top_accelerator__DOT__exec_col = VL_SCOPED_RAND_RESET_I(2, __VscopeHash, 10642763094112959458ull);
    vlSelf->top_accelerator__DOT__pp_col = VL_SCOPED_RAND_RESET_I(2, __VscopeHash, 18030115576709839895ull);
    vlSelf->top_accelerator__DOT__cap_col = VL_SCOPED_RAND_RESET_I(2, __VscopeHash, 17301523845026309809ull);
    vlSelf->top_accelerator__DOT__dly_pp_col = VL_SCOPED_RAND_RESET_I(2, __VscopeHash, 8702408327327052316ull);
    vlSelf->top_accelerator__DOT__pending_pp = VL_SCOPED_RAND_RESET_I(1, __VscopeHash, 14507699837737795165ull);
    vlSelf->top_accelerator__DOT__pp_inst__DOT__out = VL_SCOPED_RAND_RESET_I(8, __VscopeHash, 16464680305354033877ull);
    vlSelf->top_accelerator__DOT__spad_inst__DOT__rdata = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 6976257110552624524ull);
    vlSelf->top_accelerator__DOT__spad_inst__DOT__bank0[0] = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 4463494258532935737ull);
    VL_UNPACKED_FILL(vlSelf->top_accelerator__DOT__spad_inst__DOT__bank0.data(), sizeof(vlSelf->top_accelerator__DOT__spad_inst__DOT__bank0[0]), 512);
    vlSelf->top_accelerator__DOT__spad_inst__DOT__bank1[0] = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 1311892118301017121ull);
    VL_UNPACKED_FILL(vlSelf->top_accelerator__DOT__spad_inst__DOT__bank1.data(), sizeof(vlSelf->top_accelerator__DOT__spad_inst__DOT__bank1[0]), 512);
    vlSelf->__Vdfg_Regularize_623 = 0;
    vlSelf->__Vdfg_Regularize_624 = 0;
    vlSelf->__Vdfg_Regularize_625 = 0;
    vlSelf->__Vdfg_Regularize_626 = 0;
    vlSelf->__Vdfg_Regularize_628 = 0;
    vlSelf->__Vdfg_Regularize_629 = 0;
    vlSelf->__Vdfg_Regularize_630 = 0;
    vlSelf->__Vdfg_Regularize_631 = 0;
    vlSelf->__Vdfg_Regularize_632 = 0;
    vlSelf->__Vdfg_Regularize_634 = 0;
    vlSelf->__Vdly__top_accelerator__DOT__state_4 = 0;
    vlSelf->__Vdly__top_accelerator__DOT__exec_col_5 = 0;
    vlSelf->__VstlTriggered[0] = 0;
    VL_UNPACKED_FILL(vlSelf->__VstlTriggered.data(), sizeof(vlSelf->__VstlTriggered[0]), 1);
    vlSelf->__VicoTriggered[0] = 0;
    VL_UNPACKED_FILL(vlSelf->__VicoTriggered.data(), sizeof(vlSelf->__VicoTriggered[0]), 2);
    vlSelf->__Vtrigprevexpr___TOP__clk__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__reset__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__cmd_valid__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__cmd_opcode__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__cmd_funct7__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__cmd_funct3__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__cmd_rs1__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__cmd_rs2__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__cmd_rd__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__resp_ready__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__mem_req_ready__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__mem_resp_valid__0 = 0;
    vlSelf->__Vtrigprevexpr___TOP__mem_resp_rdata__0 = 0;
    vlSelf->__VactTriggered[0] = 0;
    VL_UNPACKED_FILL(vlSelf->__VactTriggered.data(), sizeof(vlSelf->__VactTriggered[0]), 1);
    vlSelf->__Vtrigprevexpr___TOP__clk__1 = 0;
    vlSelf->__VnbaTriggered[0] = 0;
    VL_UNPACKED_FILL(vlSelf->__VnbaTriggered.data(), sizeof(vlSelf->__VnbaTriggered[0]), 1);
}
