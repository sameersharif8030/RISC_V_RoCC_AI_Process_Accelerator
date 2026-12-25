// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtop_accelerator.h for the primary calling header

#include "Vtop_accelerator__pch.h"

void Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0(Vtop_accelerator_mac_pe* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+          Vtop_accelerator_mac_pe___nba_sequent__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    vlSelfRef.acc = ((::IData)(vlSymsp->vlInst.TOP.__VprimaryPorts.reset)
                      ? 0U : (((::IData)(vlSymsp->vlInst.TOP.top_accelerator__DOT__mac_en)
                                ? (VL_GTS_IQQ(33, 0x0000000180000000ULL, vlSelfRef.__PVT__acc_ext)
                                    ? 0x80000000U : 
                                   (VL_LTS_IQQ(33, 0x000000007fffffffULL, vlSelfRef.__PVT__acc_ext)
                                     ? 0x7fffffffU : vlSelfRef.acc))
                                : vlSelfRef.acc) & 
                              (- (::IData)((1U & (~ (::IData)(vlSymsp->vlInst.TOP.top_accelerator__DOT__mac_clear_acc)))))));
    vlSelfRef.__PVT__acc_ext = (((::QData)((::IData)(
                                                     (vlSelfRef.acc 
                                                      >> 0x0000001fU))) 
                                 << 0x00000020U) | (::QData)((::IData)(vlSelfRef.acc)));
}
