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

// Tests for tests/YosysTests/frontends/read_aiger_latch
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a testbench of a latch design read from AIGER.
// Source under test: tests/YosysTests/frontends/common.v (47 lines),
// tests/YosysTests/frontends/read_aiger_latch/testbench.v (43 lines); the lines checked are quoted with each
// test.
// (The module top that testbench instantiates is written by Yosys from aiger.aiger (AIGER); there is no
// Verilog definition of top, so it is not compiled and uut is checked as written.)
// Checked:
//   - 6.7, 6.8: the nets and variables of testbench; dinA and lat are initialized to 0
//   - 23.3.2.2: uut is an instance of top connected by name to en and doutB (the connection of __1__ is a comment)
//   - 9.2.1, 9.2.2: one initial and two always procedures
//   - 9.4.2, 9.4.2.2, 12.4, 10.4.2: 'always @(posedge en)', and 'always @(* ) if ( en ) lat <= dinA;' with an
//     implicit event control
//   - 9.3.1, 9.4.1, 10.4.2, 11.4.3: the block '#3; dinA <= dinA + 1;' of 'always @(posedge en)'
//   - 23.3.2.2: lat_test is an instance of assert_dff connected to en, doutB and lat
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_comb take inputs and hold one always
//     procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/if_stmt.h>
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

class YosysTestsReadAigerLatchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "read_aiger_latch.hlc"}); }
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

// 6.7, 6.8: testbench.v lines 2 and 18-20, 'reg en;', 'reg dinA = 0;', 'wire doutB;', 'reg lat = 0;'
TEST_F(YosysTestsReadAigerLatchTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("doutB", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'doutB' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: doutB is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("doutB", module->getVariables()), nullptr)
        << "6.5: doutB is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("en", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'en' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: en is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("en", module->getNets()), nullptr) << "6.5: en is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("dinA", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'dinA' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: dinA is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("dinA", module->getNets()), nullptr) << "6.5: dinA is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("lat", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'lat' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: lat is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("lat", module->getNets()), nullptr) << "6.5: lat is a variable, not a net";
  }
}

// 6.8: testbench.v lines 2, 18 and 20 -- dinA and lat are initialized to 0, en is not.
TEST_F(YosysTestsReadAigerLatchTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("dinA", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'dinA' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: dinA has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: dinA is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("lat", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'lat' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: lat has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: lat is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("en", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'en' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: en is declared without an initializer";
  }
}

// 23.3.2.2: testbench.v lines 22-26, 'top uut ( .clk (en ), //.__1__ (dinA ), .__1b__ (doutB ) );'
// -- the connection of __1__ is a comment, so two connections remain.
TEST_F(YosysTestsReadAigerLatchTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  ASSERT_NE(instance->getTypespec(), nullptr) << "23.3.2: uut names no module";
  EXPECT_EQ(instance->getTypespec()->getName(), std::string_view("top")) << "23.3.2: uut is an instance of top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
  {
    // .clk(en)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("en", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'en' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clk connects the variable en";
  }
  {
    // .__1b__(doutB)
    const hldb::NamedArgument *const argument = getArgument(instance, "__1b__");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .__1b__ is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .__1b__ is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("doutB", module->getNets());
    ASSERT_NE(expected, nullptr) << "'doutB' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .__1b__ connects the net doutB";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4, 28 and 34 -- one initial and two always procedures.
TEST_F(YosysTestsReadAigerLatchTest, TestbenchProcedures) {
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

// 9.4.2, 9.4.2.2, 12.4, 10.4.2: testbench.v line 28, 'always @(posedge en)', and lines 34-36,
// 'always @(* ) if ( en ) lat <= dinA;' -- an implicit event control over an if statement without else.
TEST_F(YosysTestsReadAigerLatchTest, TestbenchEventControls) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::EventControl *edge = nullptr;
  const hldb::EventControl *implicit = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    ASSERT_NE(control, nullptr) << "9.4.2: each always procedure starts with an event control";
    if (control->getIsImplicitControl()) {
      implicit = control;
    } else {
      edge = control;
    }
  }
  ASSERT_NE(edge, nullptr) << "9.4.2: 'always @(posedge en)' not found";
  const hldb::Operation *const posedge = edge->getCondition<hldb::Operation>();
  ASSERT_NE(posedge, nullptr) << "9.4.2: '@(posedge en)' is an edge event";
  EXPECT_EQ(posedge->getOpType(), vpiPosedgeOp) << "9.4.2: the event is posedge";
  ASSERT_NE(posedge->getOperands(), nullptr) << "9.4.2: the edge has no operand";
  ASSERT_EQ(posedge->getOperands()->size(), 1u) << "9.4.2: the edge has one operand";
  const hldb::Variable *const en = hldb::findByName<hldb::Variable>("en", module->getVariables());
  ASSERT_NE(en, nullptr) << "6.8: the variable en is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(posedge->getOperands()->at(0)), en) << "9.4.2: the edge is on en";
  ASSERT_NE(implicit, nullptr) << "9.4.2.2: 'always @(* )' is an implicit event control";
  const hldb::IfStmt *const choice = implicit->getStmt<hldb::IfStmt>();
  ASSERT_NE(choice, nullptr) << "12.4: 'if ( en ) lat <= dinA;' is an if statement without else";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(choice->getCondition()), en) << "12.4: the condition is en";
  const hldb::Assignment *const assignment = choice->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr) << "10.4.2: the if statement controls an assignment";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  const hldb::Variable *const lat = hldb::findByName<hldb::Variable>("lat", module->getVariables());
  ASSERT_NE(lat, nullptr) << "6.8: the variable lat is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), lat) << "10.4.2: the assignment writes lat";
  const hldb::Variable *const dinA = hldb::findByName<hldb::Variable>("dinA", module->getVariables());
  ASSERT_NE(dinA, nullptr) << "6.8: the variable dinA is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getRhs()), dinA) << "10.4.2: the value is dinA";
}

// 9.3.1, 9.4.1, 10.4.2: testbench.v lines 28-31, 'always @(posedge en) begin #3; dinA <= dinA + 1; end'
// -- '#3;' is a delay control with a null statement, so the block holds two statements.
TEST_F(YosysTestsReadAigerLatchTest, TestbenchDelayedUpdate) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  const hldb::Begin *block = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Always) continue;
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    if ((control != nullptr) && (control->getStmt<hldb::Begin>() != nullptr)) block = control->getStmt<hldb::Begin>();
  }
  ASSERT_NE(block, nullptr) << "9.3.1: the always procedure of line 28 controls a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 2u) << "9.3.1: '#3;', 'dinA <= dinA + 1;'";
  const hldb::DelayControl *const delay = any_cast<hldb::DelayControl>(block->getStmts()->at(0));
  ASSERT_NE(delay, nullptr) << "9.4.1: the first statement is a delay control";
  const hldb::Constant *const value = delay->getDelay<hldb::Constant>();
  ASSERT_NE(value, nullptr) << "9.4.1: the delay is a constant";
  EXPECT_EQ(value->getDecompile(), std::string_view("3")) << "9.4.1: the first statement is #3";
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(1));
  ASSERT_NE(assignment, nullptr) << "10.4.2: the second statement is an assignment";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  const hldb::Variable *const dinA = hldb::findByName<hldb::Variable>("dinA", module->getVariables());
  ASSERT_NE(dinA, nullptr) << "6.8: the variable dinA is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), dinA) << "10.4.2: the assignment writes dinA";
  const hldb::Operation *const sum = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(sum, nullptr) << "11.4.3: the value is an operation";
  EXPECT_EQ(sum->getOpType(), vpiAddOp) << "11.4.3: 'dinA + 1' is an addition";
  ASSERT_NE(sum->getOperands(), nullptr) << "11.4.3: the addition has no operand";
  ASSERT_EQ(sum->getOperands()->size(), 2u) << "11.4.3: the addition has two operands";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(sum->getOperands()->at(0)), dinA) << "11.4.3: the first operand is dinA";
  const hldb::Constant *const one = any_cast<hldb::Constant>(sum->getOperands()->at(1));
  ASSERT_NE(one, nullptr) << "11.4.3: the second operand is a constant";
  EXPECT_EQ(one->getDecompile(), std::string_view("1")) << "11.4.3: 'dinA + 1'";
}

// 23.3.2.2: testbench.v line 41, 'assert_dff lat_test(.clk(en), .test(doutB), .pat(lat));'
TEST_F(YosysTestsReadAigerLatchTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("lat_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'lat_test' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'lat_test' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("assert_dff")) << "23.3.2: lat_test is an instance of assert_dff";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_dff is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: lat_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  {
    // .clk(en)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .clk is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("en", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'en' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .clk connects the variable en";
  }
  {
    // .test(doutB)
    const hldb::NamedArgument *const argument = getArgument(instance, "test");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .test is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .test is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("doutB", module->getNets());
    ASSERT_NE(expected, nullptr) << "'doutB' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.2: .test connects the net doutB";
  }
  {
    // .pat(lat)
    const hldb::NamedArgument *const argument = getArgument(instance, "pat");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .pat is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .pat is a connection by name";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("lat", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'lat' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.2: .pat connects the variable lat";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsReadAigerLatchTest, CheckerModules) {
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
