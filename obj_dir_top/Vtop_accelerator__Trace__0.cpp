// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Tracing implementation internals

#include "verilated_vcd_c.h"
#include "Vtop_accelerator__Syms.h"


void Vtop_accelerator___024root__trace_chg_0_sub_0(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp);

void Vtop_accelerator___024root__trace_chg_0(void* voidSelf, VerilatedVcd::Buffer* bufp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root__trace_chg_0\n"); );
    // Body
    Vtop_accelerator___024root* const __restrict vlSelf VL_ATTR_UNUSED = static_cast<Vtop_accelerator___024root*>(voidSelf);
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    if (VL_UNLIKELY(!vlSymsp->__Vm_activity)) return;
    Vtop_accelerator___024root__trace_chg_0_sub_0((&vlSymsp->vlInst.TOP), bufp);
}

void Vtop_accelerator___024root__trace_chg_dtype____0(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp, uint32_t offset, const ::VlUnpacked<::IData/*31:0*/, 16>& __VdtypeVar);
void Vtop_accelerator___024root__trace_chg_dtype____1(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp, uint32_t offset, const ::VlUnpacked<::IData/*31:0*/, 4>& __VdtypeVar);
void Vtop_accelerator___024root__trace_chg_dtype____2(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp, uint32_t offset, const ::VlUnpacked<::CData/*7:0*/, 4>& __VdtypeVar);
extern const ::VlWide<128>/*4095:0*/ Vtop_accelerator__ConstPool__CONST_1;
extern const ::VlWide<128>/*4095:0*/ Vtop_accelerator__ConstPool__CONST_0;

void Vtop_accelerator___024root__trace_chg_0_sub_0(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root__trace_chg_0_sub_0\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Locals
    ::VlWide<4>/*127:0*/ __Vtemp_2;
    // Body
    uint32_t* const oldp VL_ATTR_UNUSED = bufp->oldp(vlSymsp->__Vm_baseCode + 0);
    if (VL_UNLIKELY((vlSelfRef.__VtraceActivity[1U]))) {
        Vtop_accelerator___024root__trace_chg_dtype____0(vlSelf, bufp, 0, vlSelfRef.top_accelerator__DOT__cfg_reg);
        bufp->chgBit(oldp+16,(vlSelfRef.top_accelerator__DOT__error_flag));
        Vtop_accelerator___024root__trace_chg_dtype____1(vlSelf, bufp, 17, vlSelfRef.top_accelerator__DOT__bias_reg);
        bufp->chgIData(oldp+21,(vlSelfRef.top_accelerator__DOT__bi),32);
        bufp->chgCData(oldp+22,(vlSelfRef.top_accelerator__DOT__dma_state),3);
        bufp->chgSData(oldp+23,(vlSelfRef.top_accelerator__DOT__dma_words_remaining),16);
        bufp->chgSData(oldp+24,(vlSelfRef.top_accelerator__DOT__dma_spad_addr),16);
        bufp->chgIData(oldp+25,(vlSelfRef.top_accelerator__DOT__dma_mem_addr),32);
        Vtop_accelerator___024root__trace_chg_dtype____2(vlSelf, bufp, 26, vlSelfRef.top_accelerator__DOT__out_buf);
        bufp->chgCData(oldp+30,(vlSelfRef.top_accelerator__DOT__state),4);
        bufp->chgBit(oldp+31,(vlSelfRef.top_accelerator__DOT__mac_en));
        bufp->chgBit(oldp+32,(vlSelfRef.top_accelerator__DOT__mac_clear_acc));
        bufp->chgBit(oldp+33,(vlSelfRef.top_accelerator__DOT__mac_w_load));
        __Vtemp_2[0U] = (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                         + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                            + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                               + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc)));
        __Vtemp_2[1U] = (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                         + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                            + (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                               + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc)));
        __Vtemp_2[2U] = (::IData)((((::QData)((::IData)(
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
        __Vtemp_2[3U] = (::IData)(((((::QData)((::IData)(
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
        bufp->chgWData(oldp+34,(__Vtemp_2),128);
        bufp->chgBit(oldp+38,(((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                               | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                  | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                     | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                        | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                                           | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                              | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                 | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                                    | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                                                       | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                                          | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                             | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                                                | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                                                                   | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                                                      | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                                         | (::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf))))))))))))))))));
        bufp->chgIData(oldp+39,(vlSelfRef.top_accelerator__DOT__pp_acc),32);
        bufp->chgIData(oldp+40,(vlSelfRef.top_accelerator__DOT__pp_bias),32);
        bufp->chgCData(oldp+41,(vlSelfRef.top_accelerator__DOT__pp_shift),8);
        bufp->chgBit(oldp+42,(vlSelfRef.top_accelerator__DOT__pp_en));
        bufp->chgCData(oldp+43,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__out),8);
        bufp->chgBit(oldp+44,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__sat));
        bufp->chgIData(oldp+45,(vlSelfRef.top_accelerator__DOT__spad_inst__DOT__rdata),32);
        bufp->chgCData(oldp+46,(vlSelfRef.top_accelerator__DOT__exec_col),2);
        bufp->chgCData(oldp+47,(vlSelfRef.top_accelerator__DOT__pp_col),2);
        bufp->chgCData(oldp+48,(vlSelfRef.top_accelerator__DOT__cap_col),2);
        bufp->chgBit(oldp+49,(vlSelfRef.top_accelerator__DOT__pending_pp));
        bufp->chgCData(oldp+50,((3U & (vlSelfRef.top_accelerator__DOT__cfg_reg[3U] 
                                       - (::IData)(1U)))),2);
        bufp->chgIData(oldp+51,((vlSelfRef.top_accelerator__DOT__cfg_reg[3U] 
                                 - (::IData)(1U))),32);
        bufp->chgBit(oldp+52,((1U & ((8U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                      ? ((~ ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                                             >> 2U)) 
                                         & (::IData)(
                                                     (1U 
                                                      != 
                                                      (3U 
                                                       & (::IData)(vlSelfRef.top_accelerator__DOT__state)))))
                                      : (::IData)(vlSelfRef.__Vdfg_Regularize_726)))));
        bufp->chgIData(oldp+53,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[3U][3U]),32);
        bufp->chgIData(oldp+54,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[3U][2U]),32);
        bufp->chgIData(oldp+55,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[3U][1U]),32);
        bufp->chgIData(oldp+56,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[3U][0U]),32);
        bufp->chgIData(oldp+57,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[2U][3U]),32);
        bufp->chgIData(oldp+58,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[2U][2U]),32);
        bufp->chgIData(oldp+59,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[2U][1U]),32);
        bufp->chgIData(oldp+60,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[2U][0U]),32);
        bufp->chgIData(oldp+61,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[1U][3U]),32);
        bufp->chgIData(oldp+62,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[1U][2U]),32);
        bufp->chgIData(oldp+63,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[1U][1U]),32);
        bufp->chgIData(oldp+64,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[1U][0U]),32);
        bufp->chgIData(oldp+65,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[0U][3U]),32);
        bufp->chgIData(oldp+66,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[0U][2U]),32);
        bufp->chgIData(oldp+67,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[0U][1U]),32);
        bufp->chgIData(oldp+68,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_acc[0U][0U]),32);
        bufp->chgBit(oldp+69,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[3U][3U]));
        bufp->chgBit(oldp+70,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[3U][2U]));
        bufp->chgBit(oldp+71,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[3U][1U]));
        bufp->chgBit(oldp+72,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[3U][0U]));
        bufp->chgBit(oldp+73,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[2U][3U]));
        bufp->chgBit(oldp+74,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[2U][2U]));
        bufp->chgBit(oldp+75,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[2U][1U]));
        bufp->chgBit(oldp+76,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[2U][0U]));
        bufp->chgBit(oldp+77,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[1U][3U]));
        bufp->chgBit(oldp+78,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[1U][2U]));
        bufp->chgBit(oldp+79,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[1U][1U]));
        bufp->chgBit(oldp+80,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[1U][0U]));
        bufp->chgBit(oldp+81,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[0U][3U]));
        bufp->chgBit(oldp+82,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[0U][2U]));
        bufp->chgBit(oldp+83,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[0U][1U]));
        bufp->chgBit(oldp+84,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__pe_ovf[0U][0U]));
        bufp->chgCData(oldp+85,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[3U][3U]),8);
        bufp->chgCData(oldp+86,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[3U][2U]),8);
        bufp->chgCData(oldp+87,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[3U][1U]),8);
        bufp->chgCData(oldp+88,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[3U][0U]),8);
        bufp->chgCData(oldp+89,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[2U][3U]),8);
        bufp->chgCData(oldp+90,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[2U][2U]),8);
        bufp->chgCData(oldp+91,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[2U][1U]),8);
        bufp->chgCData(oldp+92,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[2U][0U]),8);
        bufp->chgCData(oldp+93,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[1U][3U]),8);
        bufp->chgCData(oldp+94,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[1U][2U]),8);
        bufp->chgCData(oldp+95,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[1U][1U]),8);
        bufp->chgCData(oldp+96,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[1U][0U]),8);
        bufp->chgCData(oldp+97,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[0U][3U]),8);
        bufp->chgCData(oldp+98,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[0U][2U]),8);
        bufp->chgCData(oldp+99,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[0U][1U]),8);
        bufp->chgCData(oldp+100,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg[0U][0U]),8);
        bufp->chgSData(oldp+101,((((((((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                       << 3U) | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                 << 2U)) 
                                     | (((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                         << 1U) | (::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf))) 
                                    << 0x0000000cU) 
                                   | (((((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                         << 3U) | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                   << 2U)) 
                                       | (((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                           << 1U) | (::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf))) 
                                      << 8U)) | (((
                                                   (((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                                     << 3U) 
                                                    | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                       << 2U)) 
                                                   | (((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                                       << 1U) 
                                                      | (::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf))) 
                                                  << 4U) 
                                                 | ((((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                                      << 3U) 
                                                     | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                        << 2U)) 
                                                    | (((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                                        << 1U) 
                                                       | (::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf)))))),16);
        bufp->chgQData(oldp+102,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__add_wide),33);
        bufp->chgIData(oldp+104,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__add32),32);
        bufp->chgIData(oldp+105,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__shifted),32);
        bufp->chgIData(oldp+106,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__relu),32);
        bufp->chgCData(oldp+107,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__clamped),8);
        bufp->chgBit(oldp+108,(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__sat_int));
        bufp->chgCData(oldp+109,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__0__KET__),8);
        bufp->chgIData(oldp+110,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+111,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+112,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+114,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+115,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__0__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__0__KET__))),32);
        bufp->chgQData(oldp+116,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+118,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__1__KET__),8);
        bufp->chgIData(oldp+119,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+120,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+121,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+123,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+124,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__1__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__1__KET__))),32);
        bufp->chgQData(oldp+125,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+127,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__2__KET__),8);
        bufp->chgIData(oldp+128,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+129,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+130,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+132,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+133,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__2__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__2__KET__))),32);
        bufp->chgQData(oldp+134,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+136,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__3__KET__),8);
        bufp->chgIData(oldp+137,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+138,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+139,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+141,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+142,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__3__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__0__KET____BRA__3__KET__))),32);
        bufp->chgQData(oldp+143,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+145,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__0__KET__),8);
        bufp->chgIData(oldp+146,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+147,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+148,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+150,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+151,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__0__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__0__KET__))),32);
        bufp->chgQData(oldp+152,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+154,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__1__KET__),8);
        bufp->chgIData(oldp+155,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+156,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+157,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+159,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+160,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__1__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__1__KET__))),32);
        bufp->chgQData(oldp+161,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+163,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__2__KET__),8);
        bufp->chgIData(oldp+164,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+165,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+166,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+168,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+169,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__2__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__2__KET__))),32);
        bufp->chgQData(oldp+170,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+172,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__3__KET__),8);
        bufp->chgIData(oldp+173,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+174,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+175,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+177,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+178,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__3__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__1__KET____BRA__3__KET__))),32);
        bufp->chgQData(oldp+179,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+181,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__0__KET__),8);
        bufp->chgIData(oldp+182,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+183,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+184,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+186,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+187,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__0__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__0__KET__))),32);
        bufp->chgQData(oldp+188,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+190,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__1__KET__),8);
        bufp->chgIData(oldp+191,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+192,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+193,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+195,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+196,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__1__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__1__KET__))),32);
        bufp->chgQData(oldp+197,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+199,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__2__KET__),8);
        bufp->chgIData(oldp+200,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+201,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+202,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+204,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+205,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__2__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__2__KET__))),32);
        bufp->chgQData(oldp+206,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+208,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__3__KET__),8);
        bufp->chgIData(oldp+209,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+210,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+211,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+213,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+214,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__3__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__2__KET____BRA__3__KET__))),32);
        bufp->chgQData(oldp+215,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+217,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__0__KET__),8);
        bufp->chgIData(oldp+218,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+219,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+220,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+222,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+223,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__0__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__0__KET__))),32);
        bufp->chgQData(oldp+224,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+226,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__1__KET__),8);
        bufp->chgIData(oldp+227,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+228,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+229,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+231,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+232,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__1__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__1__KET__))),32);
        bufp->chgQData(oldp+233,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+235,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__2__KET__),8);
        bufp->chgIData(oldp+236,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+237,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+238,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+240,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+241,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__2__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__2__KET__))),32);
        bufp->chgQData(oldp+242,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc)))),33);
        bufp->chgCData(oldp+244,(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__3__KET__),8);
        bufp->chgIData(oldp+245,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc),32);
        bufp->chgBit(oldp+246,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf));
        bufp->chgQData(oldp+247,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__sum_wide),33);
        bufp->chgIData(oldp+249,(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.__PVT__acc_next),32);
        bufp->chgIData(oldp+250,((((- (::IData)((1U 
                                                 & ((::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__3__KET__) 
                                                    >> 7U)))) 
                                   << 8U) | (::IData)(vlSelfRef.top_accelerator__DOT__mac_inst__DOT__w_reg__BRA__3__KET____BRA__3__KET__))),32);
        bufp->chgQData(oldp+251,((((::QData)((::IData)(
                                                       (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc 
                                                        >> 0x0000001fU))) 
                                   << 0x00000020U) 
                                  | (::QData)((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.acc)))),33);
    }
    bufp->chgBit(oldp+253,(vlSelfRef.__VprimaryPorts.clk));
    bufp->chgBit(oldp+254,(vlSelfRef.__VprimaryPorts.reset));
    bufp->chgBit(oldp+255,(vlSelfRef.__VprimaryPorts.cmd_valid));
    bufp->chgBit(oldp+256,(vlSelfRef.__VprimaryPorts.cmd_ready));
    bufp->chgCData(oldp+257,(vlSelfRef.__VprimaryPorts.cmd_opcode),7);
    bufp->chgCData(oldp+258,(vlSelfRef.__VprimaryPorts.cmd_funct7),7);
    bufp->chgCData(oldp+259,(vlSelfRef.__VprimaryPorts.cmd_funct3),3);
    bufp->chgIData(oldp+260,(vlSelfRef.__VprimaryPorts.cmd_rs1),32);
    bufp->chgIData(oldp+261,(vlSelfRef.__VprimaryPorts.cmd_rs2),32);
    bufp->chgCData(oldp+262,(vlSelfRef.__VprimaryPorts.cmd_rd),5);
    bufp->chgBit(oldp+263,(vlSelfRef.__VprimaryPorts.resp_valid));
    bufp->chgBit(oldp+264,(vlSelfRef.__VprimaryPorts.resp_ready));
    bufp->chgCData(oldp+265,(vlSelfRef.__VprimaryPorts.resp_rd),5);
    bufp->chgIData(oldp+266,(vlSelfRef.__VprimaryPorts.resp_data),32);
    bufp->chgBit(oldp+267,(vlSelfRef.__VprimaryPorts.mem_req_valid));
    bufp->chgBit(oldp+268,(vlSelfRef.__VprimaryPorts.mem_req_ready));
    bufp->chgIData(oldp+269,(vlSelfRef.__VprimaryPorts.mem_req_addr),32);
    bufp->chgBit(oldp+270,(vlSelfRef.__VprimaryPorts.mem_resp_valid));
    bufp->chgIData(oldp+271,(vlSelfRef.__VprimaryPorts.mem_resp_rdata),32);
    bufp->chgBit(oldp+272,((0x0bU == (::IData)(vlSelfRef.__VprimaryPorts.cmd_opcode))));
    bufp->chgBit(oldp+273,((1U & ((::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3) 
                                  >> 2U))));
    bufp->chgBit(oldp+274,((1U & ((::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3) 
                                  >> 1U))));
    bufp->chgBit(oldp+275,((1U & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct3))));
    bufp->chgCData(oldp+276,((((2U & (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
                                ? (((::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid)
                                     ? ((1U == (::IData)(vlSelfRef.top_accelerator__DOT__dma_words_remaining))
                                         ? 3U : 1U)
                                     : (::IData)(vlSelfRef.top_accelerator__DOT__dma_state)) 
                                   & (- (::IData)((1U 
                                                   & (~ (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))))))
                                : ((1U & (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
                                    ? ((::IData)(vlSelfRef.__VprimaryPorts.mem_req_ready)
                                        ? 2U : (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))
                                    : (::IData)(vlSelfRef.top_accelerator__DOT__dma_state))) 
                              & (- (::IData)((1U & 
                                              (~ ((::IData)(vlSelfRef.top_accelerator__DOT__dma_state) 
                                                  >> 2U))))))),3);
    bufp->chgCData(oldp+277,((0x0000000fU & ((8U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                              ? (((2U 
                                                   & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                   ? 0x0dU
                                                   : 
                                                  (0x0dU 
                                                   & (- (::IData)(
                                                                  (1U 
                                                                   & (~ (::IData)(vlSelfRef.top_accelerator__DOT__state))))))) 
                                                 & (- (::IData)(
                                                                (1U 
                                                                 & (~ 
                                                                    ((::IData)(vlSelfRef.top_accelerator__DOT__state) 
                                                                     >> 2U))))))
                                              : ((4U 
                                                  & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                  ? 
                                                 ((2U 
                                                   & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                   ? 
                                                  ((1U 
                                                    & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                    ? 0x0dU
                                                    : 
                                                   ((3U 
                                                     == (::IData)(vlSelfRef.top_accelerator__DOT__pp_col))
                                                     ? 7U
                                                     : 6U))
                                                   : 
                                                  ((1U 
                                                    & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                    ? 
                                                   (((::IData)(vlSelfRef.top_accelerator__DOT__exec_col) 
                                                     == 
                                                     (3U 
                                                      & (vlSelfRef.top_accelerator__DOT__cfg_reg[3U] 
                                                         - (::IData)(1U))))
                                                     ? 6U
                                                     : 5U)
                                                    : (::IData)(vlSelfRef.__Vdfg_Regularize_725)))
                                                  : 
                                                 ((2U 
                                                   & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                   ? 
                                                  ((1U 
                                                    & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                    ? (::IData)(vlSelfRef.__Vdfg_Regularize_725)
                                                    : 0x0dU)
                                                   : 
                                                  ((1U 
                                                    & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                                                    ? 
                                                   ((::IData)(vlSelfRef.top_accelerator__DOT__error_set)
                                                     ? 0x0cU
                                                     : Vtop_accelerator__ConstPool__CONST_1
                                                    [
                                                    (0x07ffffffU 
                                                     & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))])
                                                    : 
                                                   ((::IData)(vlSelfRef.__Vdfg_Regularize_724)
                                                     ? 1U
                                                     : (::IData)(vlSelfRef.top_accelerator__DOT__state)))))))),4);
    bufp->chgBit(oldp+278,(vlSelfRef.top_accelerator__DOT__spad_we));
    bufp->chgSData(oldp+279,(vlSelfRef.top_accelerator__DOT__spad_addr),10);
    bufp->chgIData(oldp+280,(vlSelfRef.top_accelerator__DOT__spad_wdata),32);
    bufp->chgBit(oldp+281,((6U >= (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))));
    bufp->chgBit(oldp+282,((::IData)(((0U == (0x78U 
                                              & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))) 
                                      & ((4U & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))
                                          ? ((2U & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))
                                              ? ((~ (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)) 
                                                 & (::IData)(vlSelfRef.__Vdfg_Regularize_728))
                                              : ((1U 
                                                  & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))
                                                  ? (::IData)(vlSelfRef.__Vdfg_Regularize_727)
                                                  : (::IData)(vlSelfRef.__Vdfg_Regularize_728)))
                                          : (::IData)(vlSelfRef.__Vdfg_Regularize_727))))));
    bufp->chgBit(oldp+283,(vlSelfRef.top_accelerator__DOT__error_set));
    bufp->chgBit(oldp+284,(((0U == (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7)) 
                            & (::IData)(vlSelfRef.__Vdfg_Regularize_724))));
    bufp->chgCData(oldp+285,((0x0000000fU & Vtop_accelerator__ConstPool__CONST_0
                              [(0x07ffffffU & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))])),4);
    bufp->chgIData(oldp+286,(((8U & (::IData)(vlSelfRef.top_accelerator__DOT__state))
                               ? ((((- (::IData)((1U 
                                                  & (vlSelfRef.top_accelerator__DOT__out_buf
                                                     [
                                                     (3U 
                                                      & vlSelfRef.__VprimaryPorts.cmd_rs1)] 
                                                     >> 7U)))) 
                                    << 8U) | vlSelfRef.top_accelerator__DOT__out_buf
                                   [(3U & vlSelfRef.__VprimaryPorts.cmd_rs1)]) 
                                  & (- (::IData)((1U 
                                                  & (~ 
                                                     (0U 
                                                      != 
                                                      (7U 
                                                       & (::IData)(vlSelfRef.top_accelerator__DOT__state))))))))
                               : ((::IData)(vlSelfRef.__Vdfg_Regularize_726)
                                   ? vlSelfRef.top_accelerator__DOT__cfg_reg
                                  [(0x0000000fU & vlSelfRef.__VprimaryPorts.cmd_rs1)]
                                   : 0U))),32);
    bufp->chgBit(oldp+287,(((::IData)(vlSelfRef.top_accelerator__DOT__error_flag) 
                            | ((::IData)(vlSelfRef.__VprimaryPorts.resp_ready) 
                               | ((::IData)(vlSelfRef.__VprimaryPorts.mem_req_ready) 
                                  | ((::IData)(vlSelfRef.__VprimaryPorts.mem_resp_valid) 
                                     | (((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                                         | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                            | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                               | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                                  | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                                                     | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                                        | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                           | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                                              | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                                                                 | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                                                    | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                                       | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf) 
                                                                          | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.ovf) 
                                                                             | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.ovf) 
                                                                                | ((::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.ovf) 
                                                                                | (::IData)(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe.ovf)))))))))))))))) 
                                        | ((::IData)(vlSelfRef.top_accelerator__DOT__pp_inst__DOT__sat) 
                                           | ((0U != vlSelfRef.__VprimaryPorts.cmd_rs2) 
                                              | ((0U 
                                                  != vlSelfRef.top_accelerator__DOT__out_buf[3U]) 
                                                 | ((0U 
                                                     != vlSelfRef.__VprimaryPorts.mem_resp_rdata) 
                                                    | ((0U 
                                                        != 
                                                        ((((vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                                            + 
                                                            (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                                             + 
                                                             (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc 
                                                              + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe.acc))) 
                                                           | (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                                              + 
                                                              (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                                               + 
                                                               (vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc 
                                                                + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe.acc)))) 
                                                          | (::IData)(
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
                                                                                + vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe.acc)))))))) 
                                                         | (::IData)(
                                                                     ((((::QData)((::IData)(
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
                                                                      >> 0x00000020U)))) 
                                                       | ((0U 
                                                           != vlSelfRef.top_accelerator__DOT__spad_inst__DOT__rdata) 
                                                          | ((0U 
                                                              != 
                                                              (0x0000000fU 
                                                               & Vtop_accelerator__ConstPool__CONST_0
                                                               [
                                                               (0x07ffffffU 
                                                                & (::IData)(vlSelfRef.__VprimaryPorts.cmd_funct7))])) 
                                                             | ((0U 
                                                                 != vlSelfRef.top_accelerator__DOT__out_buf[0U]) 
                                                                | ((0U 
                                                                    != vlSelfRef.top_accelerator__DOT__out_buf[1U]) 
                                                                   | (0U 
                                                                      != vlSelfRef.top_accelerator__DOT__out_buf[2U])))))))))))))))));
    bufp->chgBit(oldp+288,((1U & (::IData)(vlSelfRef.top_accelerator__DOT__spad_addr))));
    bufp->chgSData(oldp+289,((0x000001ffU & ((::IData)(vlSelfRef.top_accelerator__DOT__spad_addr) 
                                             >> 1U))),9);
    bufp->chgIData(oldp+290,(((1U & (::IData)(vlSelfRef.top_accelerator__DOT__spad_addr))
                               ? vlSelfRef.top_accelerator__DOT__spad_inst__DOT__bank1
                              [(0x000001ffU & ((::IData)(vlSelfRef.top_accelerator__DOT__spad_addr) 
                                               >> 1U))]
                               : vlSelfRef.top_accelerator__DOT__spad_inst__DOT__bank0
                              [(0x000001ffU & ((::IData)(vlSelfRef.top_accelerator__DOT__spad_addr) 
                                               >> 1U))])),32);
}

void Vtop_accelerator___024root__trace_chg_dtype____0(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp, uint32_t offset, const ::VlUnpacked<::IData/*31:0*/, 16>& __VdtypeVar) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root__trace_chg_dtype____0\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    uint32_t* const oldp VL_ATTR_UNUSED = bufp->oldp(vlSymsp->__Vm_baseCode +  offset);
    bufp->chgIData(oldp+0,(__VdtypeVar[0]),32);
    bufp->chgIData(oldp+1,(__VdtypeVar[1]),32);
    bufp->chgIData(oldp+2,(__VdtypeVar[2]),32);
    bufp->chgIData(oldp+3,(__VdtypeVar[3]),32);
    bufp->chgIData(oldp+4,(__VdtypeVar[4]),32);
    bufp->chgIData(oldp+5,(__VdtypeVar[5]),32);
    bufp->chgIData(oldp+6,(__VdtypeVar[6]),32);
    bufp->chgIData(oldp+7,(__VdtypeVar[7]),32);
    bufp->chgIData(oldp+8,(__VdtypeVar[8]),32);
    bufp->chgIData(oldp+9,(__VdtypeVar[9]),32);
    bufp->chgIData(oldp+10,(__VdtypeVar[10]),32);
    bufp->chgIData(oldp+11,(__VdtypeVar[11]),32);
    bufp->chgIData(oldp+12,(__VdtypeVar[12]),32);
    bufp->chgIData(oldp+13,(__VdtypeVar[13]),32);
    bufp->chgIData(oldp+14,(__VdtypeVar[14]),32);
    bufp->chgIData(oldp+15,(__VdtypeVar[15]),32);
}

void Vtop_accelerator___024root__trace_chg_dtype____1(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp, uint32_t offset, const ::VlUnpacked<::IData/*31:0*/, 4>& __VdtypeVar) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root__trace_chg_dtype____1\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    uint32_t* const oldp VL_ATTR_UNUSED = bufp->oldp(vlSymsp->__Vm_baseCode +  offset);
    bufp->chgIData(oldp+0,(__VdtypeVar[3]),32);
    bufp->chgIData(oldp+1,(__VdtypeVar[2]),32);
    bufp->chgIData(oldp+2,(__VdtypeVar[1]),32);
    bufp->chgIData(oldp+3,(__VdtypeVar[0]),32);
}

void Vtop_accelerator___024root__trace_chg_dtype____2(Vtop_accelerator___024root* vlSelf, VerilatedVcd::Buffer* bufp, uint32_t offset, const ::VlUnpacked<::CData/*7:0*/, 4>& __VdtypeVar) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root__trace_chg_dtype____2\n"); );
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    auto& vlSelfRef = std::ref(*vlSelf).get();
    // Body
    uint32_t* const oldp VL_ATTR_UNUSED = bufp->oldp(vlSymsp->__Vm_baseCode +  offset);
    bufp->chgCData(oldp+0,(__VdtypeVar[3]),8);
    bufp->chgCData(oldp+1,(__VdtypeVar[2]),8);
    bufp->chgCData(oldp+2,(__VdtypeVar[1]),8);
    bufp->chgCData(oldp+3,(__VdtypeVar[0]),8);
}

void Vtop_accelerator___024root__trace_cleanup(void* voidSelf, VerilatedVcd* /*unused*/) {
    VL_DEBUG_IF(VL_DBG_MSGF("+    Vtop_accelerator___024root__trace_cleanup\n"); );
    // Body
    Vtop_accelerator___024root* const __restrict vlSelf VL_ATTR_UNUSED = static_cast<Vtop_accelerator___024root*>(voidSelf);
    Vtop_accelerator__Syms* const __restrict vlSymsp VL_ATTR_UNUSED = vlSelf->vlSymsp;
    vlSymsp->__Vm_activity = false;
    vlSymsp->vlInst.TOP.__VtraceActivity[0U] = 0U;
    vlSymsp->vlInst.TOP.__VtraceActivity[1U] = 0U;
}
