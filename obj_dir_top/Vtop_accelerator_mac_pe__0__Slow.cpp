// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtop_accelerator.h for the primary calling header

#include "Vtop_accelerator__pch.h"

VL_ATTR_COLD void Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0(Vtop_accelerator_mac_pe* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+          Vtop_accelerator_mac_pe___stl_comb__TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe__0\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    vlSelfRef.__PVT__acc_ext = (((::QData)((::IData)(
                                                     (vlSelfRef.acc 
                                                      >> 0x0000001fU))) 
                                 << 0x00000020U) | (::QData)((::IData)(vlSelfRef.acc)));
}

VL_ATTR_COLD void Vtop_accelerator_mac_pe___ctor_var_reset(Vtop_accelerator_mac_pe* vlSelf) {
    VL_DEBUG_IF(VL_DBG_MSGF("+          Vtop_accelerator_mac_pe___ctor_var_reset\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    const uint64_t __VscopeHash = VL_MURMUR64_HASH(vlSelf->vlNamep);
    vlSelf->acc = VL_SCOPED_RAND_RESET_I(32, __VscopeHash, 14651699267163694450ull);
    vlSelf->__PVT__acc_ext = VL_SCOPED_RAND_RESET_Q(33, __VscopeHash, 16392074781170945995ull);
}
