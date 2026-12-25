// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Model implementation (design independent parts)

#include "Vtop_accelerator__pch.h"

//============================================================
// Constructors

Vtop_accelerator::Vtop_accelerator(VerilatedContext* _vcontextp__, const char* _vcname__)
    : Vtop_accelerator{_vcontextp__, _vcname__, true} {}

Vtop_accelerator::Vtop_accelerator(VerilatedContext* _vcontextp__, const char* _vcname__, bool _vcisRoot__)
    : VerilatedModel{*_vcontextp__}
    , vlSymsp{new Vtop_accelerator__Syms(contextp(), this, _vcname__, _vcisRoot__)}
    , m_evalLoop{*this, /*convergeLimit:*/ 10000}
    , clk{vlSymsp->vlInst.TOP.__VprimaryPorts.clk}
    , reset{vlSymsp->vlInst.TOP.__VprimaryPorts.reset}
    , cmd_valid{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_valid}
    , cmd_ready{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_ready}
    , cmd_opcode{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_opcode}
    , cmd_funct7{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_funct7}
    , cmd_funct3{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_funct3}
    , cmd_rs1{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_rs1}
    , cmd_rs2{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_rs2}
    , cmd_rd{vlSymsp->vlInst.TOP.__VprimaryPorts.cmd_rd}
    , resp_valid{vlSymsp->vlInst.TOP.__VprimaryPorts.resp_valid}
    , resp_ready{vlSymsp->vlInst.TOP.__VprimaryPorts.resp_ready}
    , resp_rd{vlSymsp->vlInst.TOP.__VprimaryPorts.resp_rd}
    , resp_data{vlSymsp->vlInst.TOP.__VprimaryPorts.resp_data}
    , mem_req_valid{vlSymsp->vlInst.TOP.__VprimaryPorts.mem_req_valid}
    , mem_req_ready{vlSymsp->vlInst.TOP.__VprimaryPorts.mem_req_ready}
    , mem_req_addr{vlSymsp->vlInst.TOP.__VprimaryPorts.mem_req_addr}
    , mem_req_wen{vlSymsp->vlInst.TOP.__VprimaryPorts.mem_req_wen}
    , mem_req_wdata{vlSymsp->vlInst.TOP.__VprimaryPorts.mem_req_wdata}
    , mem_resp_valid{vlSymsp->vlInst.TOP.__VprimaryPorts.mem_resp_valid}
    , mem_resp_rdata{vlSymsp->vlInst.TOP.__VprimaryPorts.mem_resp_rdata}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__0__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__1__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__2__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__0__KET____DOT__gen_col__BRA__3__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__0__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__1__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__2__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__1__KET____DOT__gen_col__BRA__3__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__0__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__1__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__2__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__2__KET____DOT__gen_col__BRA__3__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__0__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__1__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__2__KET____DOT__pe}
    , __PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe{vlSymsp->vlInst.TOP.__PVT__top_accelerator__DOT__mac_inst__DOT__gen_row__BRA__3__KET____DOT__gen_col__BRA__3__KET____DOT__pe}
    , rootp{&(vlSymsp->vlInst.TOP)}
{
    // Register model with the context
    contextp()->addModel(this);
}

Vtop_accelerator::Vtop_accelerator(const char* _vcname__)
    : Vtop_accelerator(Verilated::threadContextp(), _vcname__)
{
}

//============================================================
// Destructor

Vtop_accelerator::~Vtop_accelerator() {
    delete vlSymsp;
}

//============================================================
// Evaluation function

#ifdef VL_DEBUG
void Vtop_accelerator___024root___eval_debug_assertions(Vtop_accelerator___024root* vlSelf);
#endif  // VL_DEBUG
VL_ATTR_COLD void Vtop_accelerator___024root___eval_static(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_initial(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD bool Vtop_accelerator___024root___eval_stl(Vtop_accelerator___024root* vlSelf, ::CData/*0:0*/ firstIteration);
void Vtop_accelerator___024root___eval_sample(Vtop_accelerator___024root* vlSelf);
bool Vtop_accelerator___024root___eval_ico(Vtop_accelerator___024root* vlSelf, ::CData/*0:0*/ firstIteration);
bool Vtop_accelerator___024root___eval_act(Vtop_accelerator___024root* vlSelf);
bool Vtop_accelerator___024root___eval_inact(Vtop_accelerator___024root* vlSelf);
bool Vtop_accelerator___024root___eval_nba(Vtop_accelerator___024root* vlSelf);
bool Vtop_accelerator___024root___eval_obs(Vtop_accelerator___024root* vlSelf);
bool Vtop_accelerator___024root___eval_react(Vtop_accelerator___024root* vlSelf);
void Vtop_accelerator___024root___eval_postponed(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_final(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__stl(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__ico(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__act(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__nba(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__obs(Vtop_accelerator___024root* vlSelf);
VL_ATTR_COLD void Vtop_accelerator___024root___eval_dump_triggers__react(Vtop_accelerator___024root* vlSelf);

void Vtop_accelerator::eval_step() {
    VL_DEBUG_IF(VL_DBG_MSGF("+++++TOP Evaluate Vtop_accelerator::eval_step\n"); );
    m_evalLoop.eval();
}

void Vtop_accelerator::evalBegin() {
#ifdef VL_DEBUG
    // Debug assertions
    Vtop_accelerator___024root___eval_debug_assertions(&(vlSymsp->vlInst.TOP));
#endif  // VL_DEBUG
    vlSymsp->__Vm_deleter.deleteAll();
}

void Vtop_accelerator::evalEnd() {
    // Evaluate cleanup
    Verilated::endOfEval(vlSymsp->__Vm_evalMsgQp);
}

void Vtop_accelerator::evalStatic() {
    Vtop_accelerator___024root___eval_static(&(vlSymsp->vlInst.TOP));
}

void Vtop_accelerator::evalInitial() {
    Vtop_accelerator___024root___eval_initial(&(vlSymsp->vlInst.TOP));
}

bool Vtop_accelerator::evalStl(bool firstIteration) {
    return Vtop_accelerator___024root___eval_stl(&(vlSymsp->vlInst.TOP), firstIteration);
}

void Vtop_accelerator::evalSample() {
    Vtop_accelerator___024root___eval_sample(&(vlSymsp->vlInst.TOP));
}

bool Vtop_accelerator::evalIco(bool firstIteration) {
    return Vtop_accelerator___024root___eval_ico(&(vlSymsp->vlInst.TOP), firstIteration);
}

bool Vtop_accelerator::evalAct() {
    return Vtop_accelerator___024root___eval_act(&(vlSymsp->vlInst.TOP));
}

bool Vtop_accelerator::evalInact() {
    return Vtop_accelerator___024root___eval_inact(&(vlSymsp->vlInst.TOP));
}

bool Vtop_accelerator::evalNba() {
    return Vtop_accelerator___024root___eval_nba(&(vlSymsp->vlInst.TOP));
}

bool Vtop_accelerator::evalObs() {
    return Vtop_accelerator___024root___eval_obs(&(vlSymsp->vlInst.TOP));
}

bool Vtop_accelerator::evalReact() {
    return Vtop_accelerator___024root___eval_react(&(vlSymsp->vlInst.TOP));
}

void Vtop_accelerator::evalPostponed() {
    Vtop_accelerator___024root___eval_postponed(&(vlSymsp->vlInst.TOP));
}

void Vtop_accelerator::evalFinal() {
    Vtop_accelerator___024root___eval_final(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vtop_accelerator::dumpTriggersStl() {
    Vtop_accelerator___024root___eval_dump_triggers__stl(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vtop_accelerator::dumpTriggersIco() {
    Vtop_accelerator___024root___eval_dump_triggers__ico(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vtop_accelerator::dumpTriggersAct() {
    Vtop_accelerator___024root___eval_dump_triggers__act(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vtop_accelerator::dumpTriggersNba() {
    Vtop_accelerator___024root___eval_dump_triggers__nba(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vtop_accelerator::dumpTriggersObs() {
    Vtop_accelerator___024root___eval_dump_triggers__obs(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vtop_accelerator::dumpTriggersReact() {
    Vtop_accelerator___024root___eval_dump_triggers__react(&(vlSymsp->vlInst.TOP));
}

//============================================================
// Events and timing
bool Vtop_accelerator::eventsPending() { return false; }

uint64_t Vtop_accelerator::nextTimeSlot() {
    VL_FATAL_MT(__FILE__, __LINE__, "", "No delays in the design");
    return 0;
}

//============================================================
// Utilities

const char* Vtop_accelerator::name() const {
    return vlSymsp->name();
}

//============================================================
// Invoke final blocks

VL_ATTR_COLD void Vtop_accelerator::final() {
    contextp()->executingFinal(true);
    evalFinal();
    contextp()->executingFinal(false);
}

//============================================================
// Implementations of abstract methods from VerilatedModel

const char* Vtop_accelerator::hierName() const { return vlSymsp->name(); }
const char* Vtop_accelerator::modelName() const { return "Vtop_accelerator"; }
unsigned Vtop_accelerator::threads() const { return 1; }
void Vtop_accelerator::prepareClone() const { contextp()->prepareClone(); }
void Vtop_accelerator::atClone() const {
    contextp()->threadPoolpOnClone();
}
