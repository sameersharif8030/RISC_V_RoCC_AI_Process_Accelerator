// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtop_accelerator.h for the primary calling header

#include "Vtop_accelerator__pch.h"

void Vtop_accelerator___024root___ctor_var_reset(Vtop_accelerator___024root* vlSelf);

void Vtop_accelerator___024root__ctor(Vtop_accelerator___024root* vlSelf, Vtop_accelerator__Syms* symsp, const char* namep) {
    vlSelf->vlSymsp = symsp;
    vlSelf->vlNamep = strdup(namep);
    // Construct members
    // Reset structure values
    Vtop_accelerator___024root___ctor_var_reset(vlSelf);
}

Vtop_accelerator___024root::Vtop_accelerator___024root(Vtop_accelerator__Syms* symsp, const char* namep) {
    Vtop_accelerator___024root__ctor(this, symsp, namep);
}

void Vtop_accelerator___024root__dtor(Vtop_accelerator___024root* vlSelf) {
    // Destroy members
    VL_DO_DANGLING(std::free(const_cast<char*>(vlSelf->vlNamep)), vlSelf->vlNamep);
}

Vtop_accelerator___024root::~Vtop_accelerator___024root() {
    Vtop_accelerator___024root__dtor(this);
}
