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

// Tests for tests/YosysTests/equiv/equiv_make_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a counter top and a testbench.
// Source under test: tests/YosysTests/equiv/common.v (46 lines), tests/YosysTests/equiv/equiv_make_error/top.v
// (10 lines), tests/YosysTests/equiv/equiv_make_error/testbench.v (47 lines); the lines checked are quoted
// with each test.
// (synth_top.v and logic.v in the same directory are the gate design the original flow compares with top.v, a
// separate input; top1.v and top2.v are alternative definitions of top for other runs of that flow. None of
// them is compiled. In this directory the original flow expects Yosys to stop with an error, so testbench.v is
// never simulated there; it is checked here as written.)
// Checked:
//   - 23.2.2.2: the ports of top: clk and rst ('input wire', nets), count ('output reg', a variable)
//   - 9.2.2, 9.4.2: top has one always procedure on 'posedge clk or posedge rst'
//   - 12.4, 10.4.2: its body is an if-else on rst whose branches assign count with nonblocking assignments
//   - 23.3.2.2: testbench.v, uut connects top by name to clk, rst and f; f_test is an instance of assert_expr
//   - 9.2.1: testbench has two initial procedures
//   - common.v and testbench.v: the checker modules assert_dff, assert_tri, assert_Z, assert_comb and assert_expr
//     take inputs and hold one always procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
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

class YosysTestsEquivMakeErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "equiv_make_error.hlc"}); }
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

// 23.2.2.2: top.v line 1, 'module top(input wire clk,rst,output reg count);'
TEST_F(YosysTestsEquivMakeErrorTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
      {"rst", vpiInput},
      {"count", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.5, 23.2.2.2: top.v line 1 -- 'input wire' ports are nets, 'output reg' a variable.
TEST_F(YosysTestsEquivMakeErrorTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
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
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("count", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'count' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: count is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("count", module->getNets()), nullptr)
        << "6.5: count is a variable, not a net";
  }
}

// 9.2.2: top.v lines 3-8, one always procedure.
TEST_F(YosysTestsEquivMakeErrorTest, TopProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"top", 0, 1},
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

// 9.4.2: top.v line 3, 'always @(posedge clk or posedge rst)'
TEST_F(YosysTestsEquivMakeErrorTest, TopEventControl) {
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
  const std::vector<std::string> expected = {"posedge clk or posedge rst"};
  EXPECT_EQ(found, expected) << "9.4.2: the event controls of the always procedures of top";
}

// 9.3.1, 12.4, 10.4.2: top.v lines 3-8, 'begin if(rst) count <= 0; else count <= count + 1'b1; end'
TEST_F(YosysTestsEquivMakeErrorTest, TopCounterBody) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: top has one procedure";
  const hldb::EventControl *const control = module->getProcesses()->at(0)->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure starts with an event control";
  const hldb::Begin *const block = control->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr) << "9.3.1: the controlled statement is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_EQ(block->getStmts()->size(), 1u) << "9.3.1: the block holds one if-else statement";
  const hldb::IfElse *const choice = any_cast<hldb::IfElse>(block->getStmts()->at(0));
  ASSERT_NE(choice, nullptr) << "12.4: 'if(rst) ... else ...' is an if-else statement";
  const hldb::Net *const rst = hldb::findByName<hldb::Net>("rst", module->getNets());
  ASSERT_NE(rst, nullptr) << "23.2.2.2: the net rst is not declared";
  EXPECT_EQ(hldb::getActual<hldb::Net>(choice->getCondition()), rst) << "12.4: the condition is rst";
  const hldb::Variable *const count = hldb::findByName<hldb::Variable>("count", module->getVariables());
  ASSERT_NE(count, nullptr) << "23.2.2.2: the variable count is not declared";
  for (const hldb::Any *const branch : {choice->getStmt(), choice->getElseStmt()}) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(branch);
    ASSERT_NE(assignment, nullptr) << "10.4.2: each branch is an assignment";
    EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getLhs()), count) << "10.4.2: each branch writes count";
  }
}

// 23.3.2.2: testbench.v lines 21-23, 'top uut ( .clk(clk), .rst(rst), .count(f));'
TEST_F(YosysTestsEquivMakeErrorTest, TestbenchUut) {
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
    // .count(f)
    const hldb::NamedArgument *const argument = getArgument(instance, "count");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .count is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .count is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .count connects the net f";
  }
}

// 23.3.2.2: testbench.v line 32, 'assert_expr f_test(.clk(clk), .A(f));'
TEST_F(YosysTestsEquivMakeErrorTest, TestbenchChecker) {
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
    // .A(f)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .A is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(expected, nullptr) << "'f' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .A connects the net f";
  }
}

// 9.2.1: testbench.v lines 4 and 25, two initial procedures.
TEST_F(YosysTestsEquivMakeErrorTest, TestbenchProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"testbench", 2, 0},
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

// 23.2.2, 9.2.2: common.v and testbench.v -- each checker module takes inputs and
// holds one always procedure.
TEST_F(YosysTestsEquivMakeErrorTest, CheckerModules) {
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
