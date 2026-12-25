// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Symbol table implementation internals

#include "Vtop_accelerator__pch.h"


void Vtop_accelerator__Syms__ctor(Vtop_accelerator__Syms* vlSymsp, const char* namep) {
    // Setup top module instance
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP, vlSymsp, namep);
    // Check resources
    Verilated::stackCheck(77);
    // Setup names of the model and of its top module instances
    vlSymsp->__Vm_topNames[0] = vlSymsp->name();
    vlSymsp->__Vm_topNames[1] = vlSymsp->__Vm_isRoot ? Verilated::catName(vlSymsp->name(), "top_accelerator") : vlSymsp->name();
    // Setup sub module instances
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[0].gen_col[0].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[0].gen_col[1].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[0].gen_col[2].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[0].gen_col[3].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[1].gen_col[0].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[1].gen_col[1].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[1].gen_col[2].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[1].gen_col[3].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[2].gen_col[0].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[2].gen_col[1].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[2].gen_col[2].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[2].gen_col[3].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[3].gen_col[0].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[3].gen_col[1].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[3].gen_col[2].pe"));
    VL_INPLACE_CONSTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe, vlSymsp, Verilated::catName(vlSymsp->__Vm_topNames[1].c_str(), "mac_inst.gen_row[3].gen_col[3].pe"));
    // Configure time unit / time precision
    vlSymsp->_vm_contextp__->timeunit(-12);
    vlSymsp->_vm_contextp__->timeprecision(-12);
    // Setup each module's pointers to their submodules
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
    vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe = &vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
}

Vtop_accelerator__Syms::Vtop_accelerator__Syms(VerilatedContext* contextp, Vtop_accelerator* modelp, const char* namep, bool isRoot)
    : VerilatedSyms{contextp}
    // Setup internal state of the Syms class
    , __Vm_modelp{modelp}
    , __Vm_isRoot{isRoot}
    , __Vm_didInit{modelp->m_didInit}
{
    Vtop_accelerator__Syms__ctor(this, namep);
}

void Vtop_accelerator__Syms__dtor(Vtop_accelerator__Syms* vlSymsp) {
    // Tear down scopes
    // Tear down sub module instances
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe);
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe);
    // Tear down top module instance
    VL_INPLACE_DESTRUCT(vlSymsp->vlInst.TOP);
}

Vtop_accelerator__Syms::~Vtop_accelerator__Syms() {
    Vtop_accelerator__Syms__dtor(this);
}
