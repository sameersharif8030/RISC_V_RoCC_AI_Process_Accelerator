// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design internal header
// See Vtop_accelerator.h for the primary calling header

#ifndef VERILATED_VTOP_ACCELERATOR_MAC_PE_H_
#define VERILATED_VTOP_ACCELERATOR_MAC_PE_H_  // guard

#include "verilated.h"


class Vtop_accelerator__Syms;

class alignas(VL_CACHE_LINE_BYTES) Vtop_accelerator_mac_pe final {
  public:

    // TRIVIALLY CONSTRUCTIBLE STATE
    ::IData/*31:0*/ acc;
    ::QData/*32:0*/ __PVT__acc_ext;

    // INTERNAL VARIABLES
    Vtop_accelerator__Syms* vlSymsp;
    const char* vlNamep;

    // CONSTRUCTORS
    Vtop_accelerator_mac_pe(Vtop_accelerator__Syms* symsp, const char* namep);
    ~Vtop_accelerator_mac_pe();
    VL_UNCOPYABLE(Vtop_accelerator_mac_pe);
    VL_UNMOVABLE(Vtop_accelerator_mac_pe);

    // INTERNAL METHODS
};


#endif  // guard
