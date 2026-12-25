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

// Tests for tests/YosysTests/frontends/read_liberty_latch_n
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a testbench of a latch read from Liberty.
// Source under test: tests/YosysTests/frontends/common.v (47 lines),
// tests/YosysTests/frontends/read_liberty_latch_n/testbench.v (36 lines); the lines checked are quoted with
// each test.
// (The module top that testbench instantiates is written by Yosys from lib.lib (Liberty), which is not in the
// tree; there is no Verilog definition of top, so it is not compiled and uut is checked as written.)
// Checked:
//   - 6.7, 6.8: the variables in (3 bits) and patt_out (initialized to 0) and the net out of testbench
//   - 23.3.2.2, 11.5.1: uut is an instance of top connected by name to in[0], in[1], in[2] and out
//   - 9.2.1, 9.2.2: one initial and one always procedure
//   - 9.4.2, 12.4, 10.4.2: 'always @(posedge in[0] or posedge in[2]) if (in[2]) patt_out <= 0; else patt_out <=
//     in[1];'
//   - 23.3.2.2: dff_test is an instance of assert_dff connected to in[0], out and patt_out
//   - 6.7, 10.3.1: 'wire out = 0;' is a net declaration assignment
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_comb take inputs and hold one always
//     procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/if_else.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsReadLibertyLatchNTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "read_liberty_latch_n.hlc"}); }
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

// 6.7, 6.8: testbench.v lines 2-5, 'reg [2:0] in;', 'reg patt_out = 0;', 'wire out = 0;'
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: out is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "6.5: out is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'in' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 3u) << "6.9.1: in is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("in", module->getNets()), nullptr) << "6.5: in is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("patt_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'patt_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: patt_out is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("patt_out", module->getNets()), nullptr)
        << "6.5: patt_out is a variable, not a net";
  }
}

// 6.8: testbench.v lines 2 and 4 -- patt_out is initialized to 0, in is not.
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("patt_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'patt_out' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: patt_out has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: patt_out is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'in' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: in is declared without an initializer";
  }
}

// 23.3.2.2, 11.5.1: testbench.v lines 19-24, 'top uut ( .CLK(in[0]), .D(in[1]), .CLR(in[2]), .Q(out) );'
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  ASSERT_NE(instance->getTypespec(), nullptr) << "23.3.2: uut names no module";
  EXPECT_EQ(instance->getTypespec()->getName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2.2: 4 connections by name";
  {
    // .CLK(in[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "CLK");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .CLK is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CLK is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .CLK connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: in[0]";
  }
  {
    // .D(in[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "D");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .D is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .D connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[1] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("1")) << "11.5.1: in[1]";
  }
  {
    // .CLR(in[2])
    const hldb::NamedArgument *const argument = getArgument(instance, "CLR");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .CLR is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CLR is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .CLR connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[2] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("2")) << "11.5.1: in[2]";
  }
  {
    // .Q(out)
    const hldb::NamedArgument *const argument = getArgument(instance, "Q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .Q is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .Q is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(expected, nullptr) << "'out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .Q connects the net out";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 7 and 28 -- one initial and one always procedure.
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchProcedures) {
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

// 9.4.2: testbench.v line 28, 'always @(posedge in[0] or posedge in[2])'
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchEventControl) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    ASSERT_NE(control, nullptr) << "9.4.2: each always procedure of testbench starts with an event control";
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
      const hldb::Any *const operand = edge->getOperands()->at(0);
      if (const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(operand)) {
        const hldb::RefObj *const prefix = any_cast<hldb::RefObj>(select->getPrefix());
        const hldb::Constant *const index = select->getIndex<hldb::Constant>();
        text += ((prefix != nullptr) && (index != nullptr))
                    ? std::string(prefix->getName()) + "[" + std::string(index->getDecompile()) + "]"
                    : std::string("?");
        continue;
      }
      const hldb::RefObj *const signal = any_cast<hldb::RefObj>(operand);
      text += (signal != nullptr) ? std::string(signal->getName()) : std::string("?");
    }
    found.emplace_back(text);
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {"posedge in[0] or posedge in[2]"};
  EXPECT_EQ(found, expected) << "9.4.2: the event controls of the always procedures of testbench";
}

// 9.4.2, 12.4, 10.4.2: testbench.v lines 28-32, 'always @(posedge in[0] or posedge in[2]) if (in[2])
// patt_out <= 0; else patt_out <= in[1];'
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchPatternBody) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::EventControl *control = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Always) control = process->getStmt<hldb::EventControl>();
  }
  ASSERT_NE(control, nullptr) << "9.4.2: the always procedure starts with an event control";
  const hldb::IfElse *const choice = control->getStmt<hldb::IfElse>();
  ASSERT_NE(choice, nullptr) << "12.4: 'if (in[2]) ... else ...' is an if-else statement";
  const hldb::Variable *const in = hldb::findByName<hldb::Variable>("in", module->getVariables());
  ASSERT_NE(in, nullptr) << "6.8: the variable in is not declared";
  const hldb::BitSelect *const condition = choice->getCondition<hldb::BitSelect>();
  ASSERT_NE(condition, nullptr) << "12.4, 11.5.1: the condition is the bit-select in[2]";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(condition->getPrefix()), in) << "11.5.1: the condition selects in";
  const hldb::Constant *const index = condition->getIndex<hldb::Constant>();
  ASSERT_NE(index, nullptr) << "11.5.1: the index of in[2] is a constant";
  EXPECT_EQ(index->getDecompile(), std::string_view("2")) << "11.5.1: the condition is in[2]";
  const hldb::Variable *const pattOut = hldb::findByName<hldb::Variable>("patt_out", module->getVariables());
  ASSERT_NE(pattOut, nullptr) << "6.8: the variable patt_out is not declared";
  for (const hldb::Any *const branch : {choice->getStmt(), choice->getElseStmt()}) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(branch);
    ASSERT_NE(assignment, nullptr) << "10.4.2: each branch is an assignment";
    EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), pattOut) << "10.4.2: each branch writes patt_out";
  }
  const hldb::Assignment *const reset = choice->getStmt<hldb::Assignment>();
  ASSERT_NE(reset, nullptr) << "10.4.2: the if branch is an assignment";
  const hldb::Constant *const zero = reset->getRhs<hldb::Constant>();
  ASSERT_NE(zero, nullptr) << "10.4.2: the if branch assigns a constant";
  EXPECT_EQ(zero->getDecompile(), std::string_view("0")) << "10.4.2: 'patt_out <= 0'";
  const hldb::Assignment *const load = choice->getElseStmt<hldb::Assignment>();
  ASSERT_NE(load, nullptr) << "10.4.2: the else branch is an assignment";
  const hldb::BitSelect *const data = load->getRhs<hldb::BitSelect>();
  ASSERT_NE(data, nullptr) << "10.4.2, 11.5.1: the else branch assigns the bit-select in[1]";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(data->getPrefix()), in) << "11.5.1: the value selects in";
  const hldb::Constant *const dataIndex = data->getIndex<hldb::Constant>();
  ASSERT_NE(dataIndex, nullptr) << "11.5.1: the index of in[1] is a constant";
  EXPECT_EQ(dataIndex->getDecompile(), std::string_view("1")) << "11.5.1: 'patt_out <= in[1]'";
}

// 23.3.2.2: testbench.v line 34, 'assert_dff dff_test(.clk(in[0]),.test(out),.pat(patt_out));'
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("dff_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'dff_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'dff_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_dff")) << "23.3.2: dff_test is an instance of assert_dff";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_dff is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: dff_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .clk(in[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::BitSelect *const select = argument->getHighConn<hldb::BitSelect>();
    ASSERT_NE(select, nullptr) << "23.3.2.2: .clk connects a bit-select";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'in' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(select->getPrefix()), expected) << "11.5.1: the bit-select selects in";
    const hldb::Constant *const index = select->getIndex<hldb::Constant>();
    ASSERT_NE(index, nullptr) << "11.5.1: the index of in[0] is a constant";
    EXPECT_EQ(index->getDecompile(), std::string_view("0")) << "11.5.1: in[0]";
  }
  {
    // .test(out)
    const hldb::NamedArgument *const argument = getArgument(instance, "test");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .test is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .test is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(expected, nullptr) << "'out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .test connects the net out";
  }
  {
    // .pat(patt_out)
    const hldb::NamedArgument *const argument = getArgument(instance, "pat");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .pat is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .pat is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("patt_out", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'patt_out' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .pat connects the variable patt_out";
  }
}

// 6.7, 10.3.1: testbench.v line 5, 'wire out = 0;' -- a net declaration assignment: out is continuously
// assigned 0 by its declaration.
TEST_F(YosysTestsReadLibertyLatchNTest, TestbenchNetDeclarationAssignment) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::Net *const out = hldb::findByName<hldb::Net>("out", module->getNets());
  ASSERT_NE(out, nullptr) << "6.7: the net out is not declared";
  EXPECT_TRUE(out->getNetDeclAssign()) << "10.3.1: 'wire out = 0;' is a net declaration assignment";
  const hldb::Constant *const value = out->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "10.3.1: the declaration assigns a constant to out";
  EXPECT_EQ(value->getDecompile(), std::string_view("0")) << "10.3.1: 'wire out = 0;'";
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsReadLibertyLatchNTest, CheckerModules) {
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
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
