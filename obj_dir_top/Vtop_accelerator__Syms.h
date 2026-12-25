// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Symbol table internal header
//
// Internal details; most calling programs do not need this header,
// unless using verilator public meta comments.

#ifndef VERILATED_VTOP_ACCELERATOR__SYMS_H_
#define VERILATED_VTOP_ACCELERATOR__SYMS_H_  // guard

#include "verilated.h"

// INCLUDE MODEL CLASS

#include "Vtop_accelerator.h"

// INCLUDE MODULE CLASSES
#include "Vtop_accelerator___024root.h"
#include "Vtop_accelerator_mac_pe.h"

// SYMS CLASS (contains all model state)
class alignas(VL_CACHE_LINE_BYTES) Vtop_accelerator__Syms final : public VerilatedSyms {
  public:
    // INTERNAL STATE
    Vtop_accelerator* const __Vm_modelp;
    const bool __Vm_isRoot;
    std::string __Vm_topNames[2];
    VlDeleter __Vm_deleter;
    bool& __Vm_didInit;

    // MODULE INSTANCE STATE
    union {
        struct {
            Vtop_accelerator___024root     TOP;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe;
            Vtop_accelerator_mac_pe        TOP__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe;
        } vlInst;
    };

    // CONSTRUCTORS
    Vtop_accelerator__Syms(VerilatedContext* contextp, Vtop_accelerator* modelp, const char* namep, bool isRoot);
    ~Vtop_accelerator__Syms();

    // METHODS
    const char* name() const { return vlInst.TOP.vlNamep; }
};

#endif  // guard
