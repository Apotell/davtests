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

// Tests for tests/YosysTests/frontends/read_aiger_ff
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a testbench of a flip-flop design read from AIGER.
// Source under test: tests/YosysTests/frontends/common.v (47 lines),
// tests/YosysTests/frontends/read_aiger_ff/testbench.v (52 lines); the lines checked are quoted with each
// test.
// (The module top that testbench instantiates is written by Yosys from aiger.aiger (AIGER); there is no
// Verilog definition of top, so it is not compiled and uut is checked as written.)
// Checked:
//   - 6.7, 6.8: the nets and variables of testbench; only n2 of 'reg n1,n2 = 0;' has an initializer
//   - 23.3.2.2: uut is an instance of top connected by name to clk, n1, n2, n3 and n3_inv
//   - 10.3.2, 11.4.8: the continuous assignments 'assign _0_ = ~(n3p ^ n1);', 'assign n4p = n2 & ~(_0_);' and
//     'assign n3ip = ~n3p;'
//   - 9.2.1, 9.2.2, 9.4.2: one initial and two always procedures on 'posedge clk'
//   - 9.4.1, 10.4.2, 11.4.3: the block '#3; n1 <= n1 + 1; #1; n2 <= n2 + 1;' holds two delay controls and two
//     nonblocking assignments
//   - 9.4.2, 10.4.2: 'always @(posedge clk) n3p <= n4p;'
//   - 23.3.2.2: dff_test is an instance of assert_dff connected to clk, n3 and n3p
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_comb take inputs and hold one always
//     procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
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

class YosysTestsReadAigerFfTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "read_aiger_ff.hlc"}); }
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

// 6.7, 6.8: testbench.v lines 2 and 18-21, 38-39 -- 'reg clk;', 'reg n1,n2 = 0;', 'wire n3,n3_inv;',
// 'reg n3p;', 'wire n3ip;', 'wire _0_;', 'wire n4p;'
TEST_F(YosysTestsReadAigerFfTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("n3", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'n3' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: n3 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("n3", module->getVariables()), nullptr)
        << "6.5: n3 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("n3_inv", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'n3_inv' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: n3_inv is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("n3_inv", module->getVariables()), nullptr)
        << "6.5: n3_inv is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("n3ip", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'n3ip' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: n3ip is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("n3ip", module->getVariables()), nullptr)
        << "6.5: n3ip is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_0_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_0_' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _0_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_0_", module->getVariables()), nullptr)
        << "6.5: _0_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("n4p", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'n4p' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: n4p is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("n4p", module->getVariables()), nullptr)
        << "6.5: n4p is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("n1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'n1' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: n1 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("n1", module->getNets()), nullptr) << "6.5: n1 is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("n2", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'n2' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: n2 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("n2", module->getNets()), nullptr) << "6.5: n2 is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("n3p", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'n3p' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: n3p is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("n3p", module->getNets()), nullptr) << "6.5: n3p is a variable, not a net";
  }
}

// 6.8: testbench.v line 18, 'reg n1,n2 = 0;' -- the initializer belongs to n2 only.
TEST_F(YosysTestsReadAigerFfTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("n2", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'n2' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: n2 has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: n2 is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("n1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'n1' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: n1 is declared without an initializer";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("n3p", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'n3p' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: n3p is declared without an initializer";
  }
}

// 23.3.2.2: testbench.v lines 23-29, 'top uut ( .clk (clk ), .__1__ (n1 ), .__2__ (n2 ),
// .__3__ (n3 ), .__3b__ (n3_inv ) );'
TEST_F(YosysTestsReadAigerFfTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  ASSERT_NE(instance->getTypespec(), nullptr) << "23.3.2: uut names no module";
  EXPECT_EQ(instance->getTypespec()->getName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2.2: 5 connections by name";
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
    // .__1__(n1)
    const hldb::NamedArgument *const argument = getArgument(instance, "__1__");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .__1__ is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .__1__ is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("n1", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'n1' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .__1__ connects the variable n1";
  }
  {
    // .__2__(n2)
    const hldb::NamedArgument *const argument = getArgument(instance, "__2__");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .__2__ is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .__2__ is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("n2", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'n2' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .__2__ connects the variable n2";
  }
  {
    // .__3__(n3)
    const hldb::NamedArgument *const argument = getArgument(instance, "__3__");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .__3__ is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .__3__ is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("n3", module->getNets());
    ASSERT_NE(expected, nullptr) << "'n3' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .__3__ connects the net n3";
  }
  {
    // .__3b__(n3_inv)
    const hldb::NamedArgument *const argument = getArgument(instance, "__3b__");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .__3b__ is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .__3b__ is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("n3_inv", module->getNets());
    ASSERT_NE(expected, nullptr) << "'n3_inv' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .__3b__ connects the net n3_inv";
  }
}

// 10.3.2, 11.4.8: testbench.v lines 42-44, 'assign _0_ = ~(n3p ^ n1);', 'assign n4p = n2 & ~(_0_);',
// 'assign n3ip = ~n3p;'
TEST_F(YosysTestsReadAigerFfTest, TestbenchContinuousAssignments) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: testbench has no continuous assignment";
  ASSERT_EQ(module->getContAssigns()->size(), 3u) << "10.3.2: testbench has 3 continuous assignments";
  const hldb::Variable *const n1 = hldb::findByName<hldb::Variable>("n1", module->getVariables());
  ASSERT_NE(n1, nullptr) << "6.8: the variable n1 is not declared";
  const hldb::Variable *const n2 = hldb::findByName<hldb::Variable>("n2", module->getVariables());
  ASSERT_NE(n2, nullptr) << "6.8: the variable n2 is not declared";
  const hldb::Variable *const n3p = hldb::findByName<hldb::Variable>("n3p", module->getVariables());
  ASSERT_NE(n3p, nullptr) << "6.8: the variable n3p is not declared";
  const hldb::Net *const zero = hldb::findByName<hldb::Net>("_0_", module->getNets());
  ASSERT_NE(zero, nullptr) << "6.7: the net _0_ is not declared";
  const hldb::Net *const n4p = hldb::findByName<hldb::Net>("n4p", module->getNets());
  ASSERT_NE(n4p, nullptr) << "6.7: the net n4p is not declared";
  const hldb::Net *const n3ip = hldb::findByName<hldb::Net>("n3ip", module->getNets());
  ASSERT_NE(n3ip, nullptr) << "6.7: the net n3ip is not declared";
  const hldb::ContAssign *driveZero = nullptr;
  const hldb::ContAssign *driveN4p = nullptr;
  const hldb::ContAssign *driveN3ip = nullptr;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    const hldb::Net *const lhs = hldb::getActual<hldb::Net>(assign->getLhs());
    if (lhs == zero) driveZero = assign;
    if (lhs == n4p) driveN4p = assign;
    if (lhs == n3ip) driveN3ip = assign;
  }
  {
    // assign _0_ = ~(n3p ^ n1);
    ASSERT_NE(driveZero, nullptr) << "10.3.2: no continuous assignment drives _0_";
    const hldb::Operation *const negation = driveZero->getRhs<hldb::Operation>();
    ASSERT_NE(negation, nullptr) << "11.4.8: the value of _0_ is an operation";
    EXPECT_EQ(negation->getOpType(), vpiBitNegOp) << "11.4.8: '~(n3p ^ n1)' is a bitwise negation";
    ASSERT_NE(negation->getOperands(), nullptr) << "11.4.8: the negation has no operand";
    ASSERT_EQ(negation->getOperands()->size(), 1u) << "11.4.8: the negation has one operand";
    const hldb::Operation *const either = any_cast<hldb::Operation>(negation->getOperands()->at(0));
    ASSERT_NE(either, nullptr) << "11.4.8: the negated value is an operation";
    EXPECT_EQ(either->getOpType(), vpiBitXorOp) << "11.4.8: 'n3p ^ n1' is a bitwise exclusive or";
    ASSERT_NE(either->getOperands(), nullptr) << "11.4.8: the exclusive or has no operand";
    ASSERT_EQ(either->getOperands()->size(), 2u) << "11.4.8: the exclusive or has two operands";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(either->getOperands()->at(0)), n3p)
        << "11.4.8: 'n3p ^ n1' reads n3p first";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(either->getOperands()->at(1)), n1)
        << "11.4.8: 'n3p ^ n1' reads n1 second";
  }
  {
    // assign n4p = n2 & ~(_0_);
    ASSERT_NE(driveN4p, nullptr) << "10.3.2: no continuous assignment drives n4p";
    const hldb::Operation *const both = driveN4p->getRhs<hldb::Operation>();
    ASSERT_NE(both, nullptr) << "11.4.8: the value of n4p is an operation";
    EXPECT_EQ(both->getOpType(), vpiBitAndOp) << "11.4.8: 'n2 & ~(_0_)' is a bitwise and";
    ASSERT_NE(both->getOperands(), nullptr) << "11.4.8: the and has no operand";
    ASSERT_EQ(both->getOperands()->size(), 2u) << "11.4.8: the and has two operands";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(both->getOperands()->at(0)), n2) << "11.4.8: the first operand is n2";
    const hldb::Operation *const negation = any_cast<hldb::Operation>(both->getOperands()->at(1));
    ASSERT_NE(negation, nullptr) << "11.4.8: the second operand is an operation";
    EXPECT_EQ(negation->getOpType(), vpiBitNegOp) << "11.4.8: '~(_0_)' is a bitwise negation";
    ASSERT_NE(negation->getOperands(), nullptr) << "11.4.8: the negation has no operand";
    ASSERT_EQ(negation->getOperands()->size(), 1u) << "11.4.8: the negation has one operand";
    EXPECT_EQ(hldb::getActual<hldb::Net>(negation->getOperands()->at(0)), zero) << "11.4.8: '~(_0_)' negates _0_";
  }
  {
    // assign n3ip = ~n3p;
    ASSERT_NE(driveN3ip, nullptr) << "10.3.2: no continuous assignment drives n3ip";
    const hldb::Operation *const negation = driveN3ip->getRhs<hldb::Operation>();
    ASSERT_NE(negation, nullptr) << "11.4.8: the value of n3ip is an operation";
    EXPECT_EQ(negation->getOpType(), vpiBitNegOp) << "11.4.8: '~n3p' is a bitwise negation";
    ASSERT_NE(negation->getOperands(), nullptr) << "11.4.8: the negation has no operand";
    ASSERT_EQ(negation->getOperands()->size(), 1u) << "11.4.8: the negation has one operand";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(negation->getOperands()->at(0)), n3p) << "11.4.8: '~n3p' negates n3p";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4, 31 and 45 -- one initial and two always procedures.
TEST_F(YosysTestsReadAigerFfTest, TestbenchProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"testbench", 1, 2},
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

// 9.4.2: testbench.v lines 31 and 45, 'always @(posedge clk)'
TEST_F(YosysTestsReadAigerFfTest, TestbenchEventControl) {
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
      const hldb::RefObj *const signal = any_cast<hldb::RefObj>(edge->getOperands()->at(0));
      text += (signal != nullptr) ? std::string(signal->getName()) : std::string("?");
    }
    found.emplace_back(text);
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {"posedge clk", "posedge clk"};
  EXPECT_EQ(found, expected) << "9.4.2: the event controls of the always procedures of testbench";
}

// 9.4.1, 10.4.2: testbench.v lines 31-36, 'always @(posedge clk) begin #3; n1 <= n1 + 1; #1; n2 <= n2 + 1; end'
// -- '#3;' and '#1;' are delay controls with a null statement, so the block holds four statements.
TEST_F(YosysTestsReadAigerFfTest, TestbenchDelayedUpdates) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::Begin *block = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    if ((control != nullptr) && (control->getStmt<hldb::Begin>() != nullptr)) block = control->getStmt<hldb::Begin>();
  }
  ASSERT_NE(block, nullptr) << "9.3.1: the always procedure of line 31 controls a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 4u) << "9.3.1: '#3;', 'n1 <= n1 + 1;', '#1;', 'n2 <= n2 + 1;'";
  struct Delay {
    size_t m_index;
    std::string_view m_value;
  };
  for (const Delay &d : {Delay{0, "3"}, Delay{2, "1"}}) {
    const hldb::DelayControl *const delay = any_cast<hldb::DelayControl>(block->getStmts()->at(d.m_index));
    ASSERT_NE(delay, nullptr) << "9.4.1: statement " << d.m_index << " is a delay control";
    const hldb::Constant *const value = delay->getDelay<hldb::Constant>();
    ASSERT_NE(value, nullptr) << "9.4.1: the delay of statement " << d.m_index << " is a constant";
    EXPECT_EQ(value->getDecompile(), d.m_value) << "9.4.1: statement " << d.m_index << " is #" << d.m_value;
  }
  struct Update {
    size_t m_index;
    std::string_view m_variable;
  };
  for (const Update &u : {Update{1, "n1"}, Update{3, "n2"}}) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(u.m_index));
    ASSERT_NE(assignment, nullptr) << "10.4.2: statement " << u.m_index << " is an assignment";
    EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(u.m_variable, module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: the variable " << u.m_variable << " is not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), variable)
        << "10.4.2: statement " << u.m_index << " assigns " << u.m_variable;
    const hldb::Operation *const sum = assignment->getRhs<hldb::Operation>();
    ASSERT_NE(sum, nullptr) << "11.4.3: the value of statement " << u.m_index << " is an operation";
    EXPECT_EQ(sum->getOpType(), vpiAddOp) << "11.4.3: '" << u.m_variable << " + 1' is an addition";
    ASSERT_NE(sum->getOperands(), nullptr) << "11.4.3: the addition has no operand";
    ASSERT_EQ(sum->getOperands()->size(), 2u) << "11.4.3: the addition has two operands";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(sum->getOperands()->at(0)), variable)
        << "11.4.3: the first operand is " << u.m_variable;
    const hldb::Constant *const one = any_cast<hldb::Constant>(sum->getOperands()->at(1));
    ASSERT_NE(one, nullptr) << "11.4.3: the second operand is a constant";
    EXPECT_EQ(one->getDecompile(), std::string_view("1")) << "11.4.3: '" << u.m_variable << " + 1'";
  }
}

// 9.4.2, 10.4.2: testbench.v lines 45-46, 'always @(posedge clk) n3p <= n4p;'
TEST_F(YosysTestsReadAigerFfTest, TestbenchPatternRegister) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::Assignment *assignment = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    if ((control != nullptr) && (control->getStmt<hldb::Assignment>() != nullptr)) {
      assignment = control->getStmt<hldb::Assignment>();
    }
  }
  ASSERT_NE(assignment, nullptr) << "9.4.2: the always procedure of line 45 controls a single assignment";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  const hldb::Variable *const n3p = hldb::findByName<hldb::Variable>("n3p", module->getVariables());
  ASSERT_NE(n3p, nullptr) << "6.8: the variable n3p is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), n3p) << "10.4.2: the assignment writes n3p";
  const hldb::Net *const n4p = hldb::findByName<hldb::Net>("n4p", module->getNets());
  ASSERT_NE(n4p, nullptr) << "6.7: the net n4p is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Net>(assignment->getRhs()), n4p) << "10.4.2: the value is n4p";
}

// 23.3.2.2: testbench.v line 50, 'assert_dff dff_test(.clk(clk), .test(n3), .pat(n3p));'
TEST_F(YosysTestsReadAigerFfTest, TestbenchChecker) {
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
    // .test(n3)
    const hldb::NamedArgument *const argument = getArgument(instance, "test");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .test is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .test is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("n3", module->getNets());
    ASSERT_NE(expected, nullptr) << "'n3' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .test connects the net n3";
  }
  {
    // .pat(n3p)
    const hldb::NamedArgument *const argument = getArgument(instance, "pat");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .pat is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .pat is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("n3p", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'n3p' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .pat connects the variable n3p";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsReadAigerFfTest, CheckerModules) {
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
