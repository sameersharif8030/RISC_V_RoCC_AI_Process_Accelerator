// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vtop_accelerator.h for the primary calling header

#include "Vtop_accelerator__pch.h"

void Vtop_accelerator_mac_pe___ctor_var_reset(Vtop_accelerator_mac_pe* vlSelf);

void Vtop_accelerator_mac_pe__ctor(Vtop_accelerator_mac_pe* vlSelf, Vtop_accelerator__Syms* symsp, const char* namep) {
    vlSelf->vlSymsp = symsp;
    vlSelf->vlNamep = strdup(namep);
    // Construct members
    // Reset structure values
    Vtop_accelerator_mac_pe___ctor_var_reset(vlSelf);
}

Vtop_accelerator_mac_pe::Vtop_accelerator_mac_pe(Vtop_accelerator__Syms* symsp, const char* namep) {
    Vtop_accelerator_mac_pe__ctor(this, symsp, namep);
}

void Vtop_accelerator_mac_pe__dtor(Vtop_accelerator_mac_pe* vlSelf) {
    // Destroy members
    VL_DO_DANGLING(std::free(const_cast<char*>(vlSelf->vlNamep)), vlSelf->vlNamep);
}

Vtop_accelerator_mac_pe::~Vtop_accelerator_mac_pe() {
    Vtop_accelerator_mac_pe__dtor(this);
}
