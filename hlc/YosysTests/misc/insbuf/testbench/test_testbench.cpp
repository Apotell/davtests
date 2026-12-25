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

// Tests for tests/YosysTests/misc/insbuf
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a shift register top and the testbench that simulates it.
// Source under test: tests/YosysTests/misc/insbuf/top.v (20 lines), tests/YosysTests/misc/insbuf/testbench.v
// (48 lines); the lines checked are quoted with each test.
// (The original flow runs Yosys on top.v only and never simulates the testbench; both files are compiled here,
// so the testbench has the module top it instantiates.)
// Checked:
//   - 23.2.2.1, 6.8: the ports of top, out (8 bits) a variable, the others nets
//   - 9.4.2, 10.4.2, 11.4.10: 'always @(posedge clk) begin out <= out << 1; out[0] <= in; end'
//   - 6.7, 6.8: the declarations of testbench
//   - 23.3.2.2: uut connects top by name to clk, in and f
//   - 9.4.1, 10.4.2: 'always @(posedge clk) begin #3 in <= ~in; end'
//   - 23.3.2.2: f_test is an instance of assert_expr connected to clk and f[0]
//   - testbench.v: the checker module assert_expr takes inputs and holds one always procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsInsbufTestbenchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "testbench.hlc"}); }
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
  // The text of a simple expression: a name, a constant, a bit- or part-select, or an operation on those
  // (binary operations in parentheses, the conditional operator as '(c ? a : b)').
  static std::string text(const hldb::Any *expr) {
    if (expr == nullptr) return "<null>";
    if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return std::string(ref->getName());
    if (const hldb::Constant *const constant = any_cast<hldb::Constant>(expr)) {
      return std::string(constant->getDecompile());
    }
    if (const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(expr)) {
      return text(select->getPrefix()) + "[" + text(select->getIndex()) + "]";
    }
    if (const hldb::PartSelect *const select = any_cast<hldb::PartSelect>(expr)) {
      if (select->getRange() == nullptr) return "?";
      return text(select->getPrefix()) + "[" + text(select->getRange()->getLeftExpr()) + ":" +
             text(select->getRange()->getRightExpr()) + "]";
    }
    const hldb::Operation *const operation = any_cast<hldb::Operation>(expr);
    if ((operation == nullptr) || (operation->getOperands() == nullptr)) return "?";
    std::vector<std::string> operands;
    for (const hldb::Any *const operand : *operation->getOperands()) operands.emplace_back(text(operand));
    const int32_t type = operation->getOpType();
    if ((type == vpiConditionOp) && (operands.size() == 3u)) {
      return "(" + operands[0] + " ? " + operands[1] + " : " + operands[2] + ")";
    }
    static const std::map<int32_t, std::string_view> symbols = {{vpiAddOp, "+"},
                                                                {vpiSubOp, "-"},
                                                                {vpiMultOp, "*"},
                                                                {vpiBitOrOp, "|"},
                                                                {vpiBitAndOp, "&"},
                                                                {vpiLogAndOp, "&&"},
                                                                {vpiLogOrOp, "||"},
                                                                {vpiNotOp, "!"},
                                                                {vpiUnaryAndOp, "&"},
                                                                {vpiBitNegOp, "~"},
                                                                {vpiEqOp, "=="},
                                                                {vpiLShiftOp, "<<"},
                                                                {vpiLtOp, "<"},
                                                                {vpiGtOp, ">"},
                                                                {vpiPosedgeOp, "posedge "},
                                                                {vpiNegedgeOp, "negedge "}};
    const std::map<int32_t, std::string_view>::const_iterator symbol = symbols.find(type);
    if (symbol == symbols.end()) return "?";
    if (operands.size() == 1u) return std::string(symbol->second) + operands[0];
    if (operands.size() == 2u) return "(" + operands[0] + " " + std::string(symbol->second) + " " + operands[1] + ")";
    return "?";
  }
};

// 23.2.2.1: top.v lines 1-12, 'module top ( out, i, clk, o, in ); output [7:0] out; input clk,
// in; reg [7:0] out; input i; output o;'
TEST_F(YosysTestsInsbufTestbenchTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"out", vpiOutput}, {"i", vpiInput}, {"clk", vpiInput}, {"o", vpiOutput}, {"in", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 5u) << "23.2.2: 5 ports";
  for (size_t i = 0; i < 5u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.8, 23.2.2.1: top.v lines 8-12 -- 'reg [7:0] out;' completes out as a variable, the other
// ports are nets.
TEST_F(YosysTestsInsbufTestbenchTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("i", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'i' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: i is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("i", module->getVariables()), nullptr)
        << "6.5: i is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("o", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'o' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: o is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("o", module->getVariables()), nullptr)
        << "6.5: o is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: in is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in", module->getVariables()), nullptr)
        << "6.5: in is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: out is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("out", module->getNets()), nullptr) << "6.5: out is a variable, not a net";
  }
}

// 9.4.2: top.v line 14, 'always @(posedge clk)'
TEST_F(YosysTestsInsbufTestbenchTest, TopEventControl) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    ASSERT_NE(control, nullptr) << "9.4.2: each always procedure of top starts with an event control";
    std::vector<const hldb::Any *> events;
    const hldb::Operation *const either = control->getCondition<hldb::Operation>();
    if ((either != nullptr) && (either->getOpType() == vpiEventOrOp) && (either->getOperands() != nullptr)) {
      for (const hldb::Any *const operand : *either->getOperands()) events.emplace_back(operand);
    } else {
      events.emplace_back(control->getCondition());
    }
    std::string text;
    for (const hldb::Any *const event : events) {
      if (!text.empty()) text += " or ";
      const hldb::Operation *const edge = any_cast<hldb::Operation>(event);
      if ((edge == nullptr) || (edge->getOperands() == nullptr) || (edge->getOperands()->size() != 1u)) {
        text += "?";
        continue;
      }
      if (edge->getOpType() == vpiPosedgeOp) {
        text += "posedge ";
      } else if (edge->getOpType() == vpiNegedgeOp) {
        text += "negedge ";
      } else {
        text += "? ";
      }
      const hldb::RefObj *const signal = any_cast<hldb::RefObj>(edge->getOperands()->at(0));
      text += (signal != nullptr) ? std::string(signal->getName()) : std::string("?");
    }
    found.emplace_back(text);
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {"posedge clk"};
  EXPECT_EQ(found, expected) << "9.4.2: the event controls of the always procedures of top";
}

// 10.4.2, 11.4.10, 11.5.1: top.v lines 15-18, 'begin out <= out << 1; out[0] <= in; end'
TEST_F(YosysTestsInsbufTestbenchTest, TopBody) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: top has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: top has one always procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 2u) << "9.3.1: the block holds two assignments";
  const std::string_view expected[] = {"out <= (out << 1)", "out[0] <= in"};
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(i));
    ASSERT_NE(assignment, nullptr) << "10.4.2: statement " << i << " is an assignment";
    EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: statement " << i << " uses '<='";
    EXPECT_EQ(text(assignment->getLhs()) + " <= " + text(assignment->getRhs()), expected[i])
        << "10.4.2: statement " << i;
  }
}

// 6.7, 6.8: testbench.v lines 2 and 18-19, 'reg clk;', 'reg in;', 'wire [7:0] f;'
TEST_F(YosysTestsInsbufTestbenchTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'f' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: f is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("f", module->getVariables()), nullptr)
        << "6.5: f is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'in' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: in is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("in", module->getNets()), nullptr) << "6.5: in is a variable, not a net";
  }
}

// 23.3.2.2: testbench.v lines 22-24, 'top uut ( .clk(clk), .in(in), .out(f));' -- the ports i and
// o of top are left unconnected.
TEST_F(YosysTestsInsbufTestbenchTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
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
    // .in(in)
    const hldb::NamedArgument *const argument = getArgument(instance, "in");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .in is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .in is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .in connects the variable in";
  }
  {
    // .out(f)
    const hldb::NamedArgument *const argument = getArgument(instance, "out");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .out is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .out is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .out connects the net f";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4 and 26 -- one initial and one always procedure.
TEST_F(YosysTestsInsbufTestbenchTest, TestbenchProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"testbench", 1, 1},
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

// 9.4.1, 10.4.2, 11.4.8: testbench.v lines 26-29, 'always @(posedge clk) begin #3 in <= ~in; end'
TEST_F(YosysTestsInsbufTestbenchTest, TestbenchAlwaysBody) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::EventControl *control = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Always) control = process->getStmt<hldb::EventControl>();
  }
  ASSERT_NE(control, nullptr) << "9.4.2: the always procedure starts with an event control";
  EXPECT_EQ(text(control->getCondition()), std::string_view("posedge clk")) << "9.4.2: '@(posedge clk)'";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 1u) << "9.3.1: the block holds one statement";
  const hldb::DelayControl *const delay = any_cast<hldb::DelayControl>(block->getStmts()->at(0));
  ASSERT_NE(delay, nullptr) << "9.4.1: the statement is delayed by '#3'";
  const hldb::Constant *const amount = delay->getDelay<hldb::Constant>();
  ASSERT_NE(amount, nullptr) << "9.4.1: the delay is a constant";
  EXPECT_EQ(amount->getDecompile(), std::string_view("3")) << "9.4.1: '#3'";
  const hldb::Assignment *const assignment = delay->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr) << "10.4.2: the delayed statement is an assignment";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  EXPECT_EQ(text(assignment->getLhs()) + " <= " + text(assignment->getRhs()), std::string_view("in <= ~in"))
      << "10.4.2, 11.4.8: 'in <= ~in'";
}

// 23.3.2.2: testbench.v line 33, 'assert_expr f_test(.clk(clk), .A(f[0]));'
TEST_F(YosysTestsInsbufTestbenchTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("f_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'f_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'f_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_expr")) << "23.3.2: f_test is an instance of assert_expr";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_expr is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: f_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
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
    // .A(f[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .A connects a bit-select";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(select->getPrefix()), expected) << "11.5.1: the bit-select selects f";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of f[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: f[0]";
  }
}

// 23.2.2, 9.2.2: testbench.v lines 38-48 -- assert_expr takes the inputs clk and A and holds one
// always procedure.
TEST_F(YosysTestsInsbufTestbenchTest, CheckerModules) {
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
