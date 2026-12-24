/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

// Tests for tests/YosysTests/equiv/equiv_make_fsm_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a state machine FSM, its wrapper top, and a testbench.
// Source under test: tests/YosysTests/equiv/common.v (46 lines),
// tests/YosysTests/equiv/equiv_make_fsm_error/top.v (114 lines),
// tests/YosysTests/equiv/equiv_make_fsm_error/testbench.v (72 lines); the lines checked are quoted with each
// test.
// (synth_top.v and logic.v in the same directory are the gate design the original flow compares with top.v, a
// separate input, and are not compiled. In this directory the original flow expects Yosys to stop with an
// error, so testbench.v is never simulated there; it is checked here as written.)
// Checked:
//   - 23.2.2.1: the ports of FSM: clk, rst, en, ls, rs inputs and stop, busy, finish outputs, all 'wire' (nets)
//   - 6.20.2: the state parameters S0 to S14 of FSM
//   - 6.8: the variables ns, st and count of FSM
//   - 9.2.2: FSM has three always procedures
//   - 9.3.4, 12.5: the always procedure NextstProc: a named block holding a case statement with fourteen items and
//     a default
//   - 10.3.2: FSM drives stop, finish and busy with three continuous assignments
//   - 23.2.2.2, 23.3.2.2: the ports of top (nets); top instantiates FSM as u_FSM with eight connections by name
//   - 23.3.2.2: testbench.v, uut connects top by name; s_test, bs_test, f_test are instances of assert_expr
//   - 6.8: the initializers of a and b in testbench
//   - common.v and testbench.v: the checker modules assert_dff, assert_tri, assert_Z, assert_comb and assert_expr
//     take inputs and hold one always procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsEquivMakeFsmErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "equiv_make_fsm_error.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The connection of instance 'instance' to the port named 'formal' (a connection by name).
  static const hldb::NamedArgument *getArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if (instance->getArguments() == nullptr) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }
};

// 23.2.2.1: top.v lines 1-10, 'module FSM ( clk,rst, en, ls, rs, stop, busy, finish); input wire clk;
// ... output wire finish;'
TEST_F(YosysTestsEquivMakeFsmErrorTest, FsmPorts) {
  const hldb::Module *const module = getModule("FSM");
  ASSERT_NE(module, nullptr) << "module 'FSM' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput}, {"rst", vpiInput},   {"en", vpiInput},    {"ls", vpiInput},
      {"rs", vpiInput},  {"stop", vpiOutput}, {"busy", vpiOutput}, {"finish", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 8u) << "23.2.2: 8 ports";
  for (size_t i = 0; i < 8u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.1: top.v lines 2-10 -- each port is declared 'wire'.
TEST_F(YosysTestsEquivMakeFsmErrorTest, FsmPortNets) {
  const hldb::Module *const module = getModule("FSM");
  ASSERT_NE(module, nullptr) << "module 'FSM' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: rst is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "6.5: rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("en", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'en' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: en is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("en", module->getVariables()), nullptr)
        << "6.5: en is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ls", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ls' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: ls is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ls", module->getVariables()), nullptr)
        << "6.5: ls is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rs", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rs' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: rs is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rs", module->getVariables()), nullptr)
        << "6.5: rs is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("stop", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'stop' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: stop is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("stop", module->getVariables()), nullptr)
        << "6.5: stop is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("busy", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'busy' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: busy is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("busy", module->getVariables()), nullptr)
        << "6.5: busy is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("finish", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'finish' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: finish is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("finish", module->getVariables()), nullptr)
        << "6.5: finish is a net, not a variable";
  }
}

// 6.20.2: top.v line 12, 'parameter S0 = 4'b0000, S1 = 4'b0001, ..., S14 = 4'b1110;'
TEST_F(YosysTestsEquivMakeFsmErrorTest, FSMParameters) {
  const hldb::Module *const module = getModule("FSM");
  ASSERT_NE(module, nullptr) << "module 'FSM' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"S0", "4'b0000"},  {"S1", "4'b0001"},  {"S2", "4'b0010"},  {"S3", "4'b0011"},  {"S4", "4'b0100"},
      {"S5", "4'b0101"},  {"S6", "4'b0110"},  {"S7", "4'b0111"},  {"S8", "4'b1000"},  {"S9", "4'b1001"},
      {"S10", "4'b1010"}, {"S11", "4'b1011"}, {"S12", "4'b1100"}, {"S13", "4'b1101"}, {"S14", "4'b1110"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 6.8: top.v lines 14-16, 'reg [3:0] ns, st;', 'reg [2:0] count;'
TEST_F(YosysTestsEquivMakeFsmErrorTest, FSMVariables) {
  const hldb::Module *const module = getModule("FSM");
  ASSERT_NE(module, nullptr) << "module 'FSM' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("ns", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'ns' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: ns is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("ns", module->getNets()), nullptr) << "6.5: ns is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("st", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'st' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: st is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("st", module->getNets()), nullptr) << "6.5: st is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("count", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'count' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 3u) << "6.9.1: count is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("count", module->getNets()), nullptr)
        << "6.5: count is a variable, not a net";
  }
}

// 9.2.2: top.v lines 19, 27 and 71, three always procedures.
TEST_F(YosysTestsEquivMakeFsmErrorTest, FSMProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"FSM", 0, 3},
  };
  for (const Expected &e : expected) {
    const hldb::Module *const module = getModule(e.m_module);
    ASSERT_NE(module, nullptr) << "23.2: module '" << e.m_module << "' not found";
    size_t initials = 0;
    size_t always = 0;
    if (module->getProcesses() != nullptr) {
      for (const hldb::Process *const process : *module->getProcesses()) {
        if (process->getAnyType() == hldb::AnyType::Initial) ++initials;
        if (process->getAnyType() == hldb::AnyType::Always) ++always;
      }
    }
    EXPECT_EQ(initials, e.m_initials) << "9.2.1: the initial procedures of " << e.m_module;
    EXPECT_EQ(always, e.m_always) << "9.2.2: the always procedures of " << e.m_module;
  }
}

// 9.3.4, 12.5: top.v lines 27-69, 'always @* begin : NextstProc ns = st; case (st) S0: ns = S1; ... S13: ;
// default: ns = S0; endcase; end'
TEST_F(YosysTestsEquivMakeFsmErrorTest, NextStateCase) {
  const hldb::Module *const module = getModule("FSM");
  ASSERT_NE(module, nullptr) << "23.2: module 'FSM' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: FSM has no procedure";
  const hldb::Begin *block = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    if (control == nullptr) continue;
    const hldb::Begin *const candidate = control->getStmt<hldb::Begin>();
    if ((candidate != nullptr) && (candidate->getName() == "NextstProc")) block = candidate;
  }
  ASSERT_NE(block, nullptr) << "9.3.4: the block named NextstProc";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: NextstProc is empty";
  ASSERT_GE(block->getStmts()->size(), 2u) << "9.3.1: 'ns = st;' and the case statement";
  EXPECT_EQ(block->getStmts()->at(0)->getAnyType(), hldb::AnyType::Assignment) << "10.4.1: 'ns = st;'";
  ASSERT_EQ(block->getStmts()->at(1)->getAnyType(), hldb::AnyType::CaseStmt) << "12.5: 'case (st)'";
  const hldb::CaseStmt *const choice = static_cast<const hldb::CaseStmt *>(block->getStmts()->at(1));
  EXPECT_EQ(choice->getCaseType(), vpiCaseExact) << "12.5: a case statement (not casex or casez)";
  ASSERT_NE(choice->getCaseItems(), nullptr) << "12.5: the case statement has no item";
  ASSERT_EQ(choice->getCaseItems()->size(), 15u) << "12.5: fourteen items and a default";
  for (size_t i = 0; i < 14u; ++i) {
    const hldb::CaseItem *const item = choice->getCaseItems()->at(i);
    ASSERT_NE(item->getExprs(), nullptr) << "12.5: item " << i << " has an expression";
    EXPECT_EQ(item->getExprs()->size(), 1u) << "12.5: item " << i << " has one expression";
  }
  EXPECT_EQ(choice->getCaseItems()->at(14)->getExprs(), nullptr) << "12.5: the last item is the default";
}

// 23.3.2.2: testbench.v lines 26-33, 'top uut ( .clk(clk), .rst(rst), .en(en), .a(a), .b(b),
// .s(s), .bs(bs), .f(f));'
TEST_F(YosysTestsEquivMakeFsmErrorTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 8u) << "23.3.2.2: 8 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clk connects the variable clk";
  }
  {
    // .rst(rst)
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .rst is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("rst", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .rst connects the variable rst";
  }
  {
    // .en(en)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("en", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'en' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .en connects the variable en";
  }
  {
    // .a(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .a is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .a is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("a", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .a connects the variable a";
  }
  {
    // .b(b)
    const hldb::NamedArgument *const argument = getArgument(instance, "b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .b is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .b is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("b", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .b connects the variable b";
  }
  {
    // .s(s)
    const hldb::NamedArgument *const argument = getArgument(instance, "s");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .s is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .s is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("s", module->getNets());
    ASSERT_NE(expected, nullptr) << "'s' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .s connects the net s";
  }
  {
    // .bs(bs)
    const hldb::NamedArgument *const argument = getArgument(instance, "bs");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .bs is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .bs is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("bs", module->getNets());
    ASSERT_NE(expected, nullptr) << "'bs' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .bs connects the net bs";
  }
  {
    // .f(f)
    const hldb::NamedArgument *const argument = getArgument(instance, "f");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .f is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .f is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .f connects the net f";
  }
}

// 6.8: testbench.v lines 18-21, 'reg a = 0;', 'reg b = 0;', 'reg rst;', 'reg en;'
TEST_F(YosysTestsEquivMakeFsmErrorTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: b is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("rst", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'rst' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: rst is declared without an initializer";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("en", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'en' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: en is declared without an initializer";
  }
}

// 23.3.2: testbench.v lines 55-57, 'assert_expr s_test(.clk(clk), .A(s));' ...
TEST_F(YosysTestsEquivMakeFsmErrorTest, TestbenchCheckers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"s_test", "assert_expr"},
      {"bs_test", "assert_expr"},
      {"f_test", "assert_expr"},
  };
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance =
        hldb::findByName<hldb::RefInstance>(e.m_instance, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_instance << "' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "the type of '" << e.m_instance << "' is not a module";
    EXPECT_EQ(type->getDefName(), e.m_defName) << "23.3.2: " << e.m_instance << " is an instance of " << e.m_defName;
    EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module " << e.m_defName << " is defined in the file";
  }
}

// 10.3.2: top.v lines 85-89, 'assign stop = ...;', 'assign finish = ...;', 'assign busy = ...;'
TEST_F(YosysTestsEquivMakeFsmErrorTest, FsmContinuousAssignments) {
  const hldb::Module *const module = getModule("FSM");
  ASSERT_NE(module, nullptr) << "23.2: module 'FSM' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: FSM has no continuous assignment";
  EXPECT_EQ(module->getContAssigns()->size(), 3u) << "10.3.2: FSM has 3 continuous assignments";
}

// 23.2.2.2: top.v lines 94-103, 'module top ( input clk, input rst, input en, input a, input b,
// output s, output bs, output f );'
TEST_F(YosysTestsEquivMakeFsmErrorTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput}, {"rst", vpiInput}, {"en", vpiInput},  {"a", vpiInput},
      {"b", vpiInput},   {"s", vpiOutput},  {"bs", vpiOutput}, {"f", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 8u) << "23.2.2: 8 ports";
  for (size_t i = 0; i < 8u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.3.2.2: top.v lines 105-112, 'FSM u_FSM ( .clk(clk), .rst(rst), .en(en), .ls(a), .rs(b),
// .stop(s), .busy(bs), .finish(f));' -- the ports of top are nets.
TEST_F(YosysTestsEquivMakeFsmErrorTest, TopInstantiatesFsm) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_FSM", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_FSM' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_FSM' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("FSM")) << "23.3.2: u_FSM is an instance of FSM";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module FSM is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_FSM has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 8u) << "23.3.2.2: 8 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .clk connects the net clk";
  }
  {
    // .rst(rst)
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .rst is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(expected, nullptr) << "'rst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .rst connects the net rst";
  }
  {
    // .en(en)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .en is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("en", module->getNets());
    ASSERT_NE(expected, nullptr) << "'en' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .en connects the net en";
  }
  {
    // .ls(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "ls");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .ls is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .ls is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("a", module->getNets());
    ASSERT_NE(expected, nullptr) << "'a' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .ls connects the net a";
  }
  {
    // .rs(b)
    const hldb::NamedArgument *const argument = getArgument(instance, "rs");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .rs is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rs is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("b", module->getNets());
    ASSERT_NE(expected, nullptr) << "'b' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .rs connects the net b";
  }
  {
    // .stop(s)
    const hldb::NamedArgument *const argument = getArgument(instance, "stop");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .stop is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .stop is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("s", module->getNets());
    ASSERT_NE(expected, nullptr) << "'s' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .stop connects the net s";
  }
  {
    // .busy(bs)
    const hldb::NamedArgument *const argument = getArgument(instance, "busy");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .busy is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .busy is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("bs", module->getNets());
    ASSERT_NE(expected, nullptr) << "'bs' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .busy connects the net bs";
  }
  {
    // .finish(f)
    const hldb::NamedArgument *const argument = getArgument(instance, "finish");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .finish is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .finish is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .finish connects the net f";
  }
}

// 23.2.2, 9.2.2: common.v and testbench.v -- each checker module takes inputs and
// holds one always procedure.
TEST_F(YosysTestsEquivMakeFsmErrorTest, CheckerModules) {
  {
    // module assert_dff(input clk, input test, input pat);
    const hldb::Module *const module = getModule("assert_dff");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_dff' not found";
    const std::string_view names[] = {"clk", "test", "pat"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_dff has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_dff has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_dff";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_dff is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_dff has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_dff has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_dff is an always procedure";
  }
  {
    // module assert_tri(input en, input A, input B);
    const hldb::Module *const module = getModule("assert_tri");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_tri' not found";
    const std::string_view names[] = {"en", "A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_tri has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_tri has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_tri";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_tri is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_tri has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_tri has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_tri is an always procedure";
  }
  {
    // module assert_Z(input clk, input A);
    const hldb::Module *const module = getModule("assert_Z");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_Z' not found";
    const std::string_view names[] = {"clk", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_Z has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_Z has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_Z";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_Z is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_Z has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_Z has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_Z is an always procedure";
  }
  {
    // module assert_comb(input A, input B);
    const hldb::Module *const module = getModule("assert_comb");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_comb' not found";
    const std::string_view names[] = {"A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_comb has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_comb has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_comb";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_comb is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_comb has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_comb has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_comb is an always procedure";
  }
  {
    // module assert_expr(input clk, input A);
    const hldb::Module *const module = getModule("assert_expr");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_expr' not found";
    const std::string_view names[] = {"clk", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_expr has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_expr has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_expr";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_expr is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_expr has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_expr has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_expr is an always procedure";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
