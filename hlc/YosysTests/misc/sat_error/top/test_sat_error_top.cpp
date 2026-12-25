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

// Tests for tests/YosysTests/misc/sat_error/top.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a top with two submodules and initial assignments to its outputs.
// (The original flow runs Yosys on this file alone, does not simulate it, and expects Yosys to stop with an
// error; the file is compiled as it is read there.)
// Checked:
//   - 23.2.2.2, 6.7, 6.20.2: the ports, nets, variable A and parameter X of top
//   - 9.2.1, 9.2.2, 10.4.1: the two initial procedures 'A = 0' and 'cout = 0', and 'always @(posedge cin) A <= o;'
//   - 10.3.2, 11.4.11: 'assign cout = cin? y : x;'
//   - 23.3.2.2: u_mid and inst_u_rtl, their connections by name
//   - 23.2.2.2, 10.3.2: the ports and continuous assignments of middle and u_rtl
//   - 10.4.1, 6.5: cout is a net assigned procedurally: IllegalWireLhs
//
// Source under test (line numbers match the .v file):
//    1  module top
//    2  (
//    3   input x,
//    4   input y,
//    5   input cin,
//    6
//    7   output reg A,
//    8   output cout
//    9   );
//   10   parameter X = 1;
//   11   wire o;
//   12
//   13   initial A = 0;
//   14   initial cout = 0;
//   15
//   16
//   17
//   18  `ifndef BUG
//   19  always @(posedge cin)
//   20      A <= o;
//   21
//   22  assign cout =  cin? y : x;
//   23
//   24  middle u_mid (.x(x),.o(o));
//   25  u_rtl inst_u_rtl (.x(x),.o(o));
//   26  `else
//   27  assign {cout,A} =  cin - y * x;
//   28  `endif
//   29
//   30  endmodule
//   31
//   32  module middle
//   33  (
//   34      input x,
//   35      input y,
//   36      output o
//   37  );
//   38
//   39  assign o = x + y;
//   40  endmodule
//   41
//   42  module u_rtl
//   43  (
//   44      input x,
//   45      input y,
//   46      output o
//   47  );
//   48
//   49  assign o = x + y;
//   50  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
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

class YosysTestsSatErrorTopTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "top.hlc"}); }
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

// 23.2.2.2: lines 1-9, 'module top ( input x, input y, input cin, output reg A, output cout );'
TEST_F(YosysTestsSatErrorTopTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"x", vpiInput}, {"y", vpiInput}, {"cin", vpiInput}, {"A", vpiOutput}, {"cout", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 5u) << "23.2.2: 5 ports";
  for (size_t i = 0; i < 5u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: lines 3-11 -- 'output reg A' is a variable, the other ports and 'wire o;' are
// nets.
TEST_F(YosysTestsSatErrorTopTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("x", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'x' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: x is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("x", module->getVariables()), nullptr)
        << "6.5: x is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("y", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'y' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: y is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("y", module->getVariables()), nullptr)
        << "6.5: y is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("cin", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'cin' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: cin is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("cin", module->getVariables()), nullptr)
        << "6.5: cin is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("cout", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'cout' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: cout is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("cout", module->getVariables()), nullptr)
        << "6.5: cout is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("o", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'o' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: o is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("o", module->getVariables()), nullptr)
        << "6.5: o is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("A", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'A' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: A is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("A", module->getNets()), nullptr) << "6.5: A is a variable, not a net";
  }
}

// 6.20.2: line 10, 'parameter X = 1;'
TEST_F(YosysTestsSatErrorTopTest, TopParameter) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"X", "1"},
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

// 9.2.1, 9.2.2: lines 13-14 and 19, two initial procedures and one always procedure.
TEST_F(YosysTestsSatErrorTopTest, TopProcedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"top", 2, 1},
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

// 9.2.1, 10.4.1: lines 13-14, 'initial A = 0;', 'initial cout = 0;'
TEST_F(YosysTestsSatErrorTopTest, TopInitials) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.1: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() != hldb::AnyType::Initial) continue;
    const hldb::Assignment *const assignment = process->getStmt<hldb::Assignment>();
    ASSERT_NE(assignment, nullptr) << "10.4.1: each initial procedure is an assignment";
    EXPECT_TRUE(assignment->getBlocking()) << "10.4.1: '=' is a blocking assignment";
    found.emplace_back(text(assignment->getLhs()) + " = " + text(assignment->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {"A = 0", "cout = 0"};
  EXPECT_EQ(found, expected) << "10.4.1: the assignments of the initial procedures";
}

// 9.4.2, 10.4.2: lines 19-20, 'always @(posedge cin) A <= o;' (BUG is not defined, so
// the `else branch of line 27 is not compiled)
TEST_F(YosysTestsSatErrorTopTest, TopAlways) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: top has no procedure";
  const hldb::EventControl *control = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Always) control = process->getStmt<hldb::EventControl>();
  }
  ASSERT_NE(control, nullptr) << "9.4.2: the always procedure starts with an event control";
  EXPECT_EQ(text(control->getCondition()), std::string_view("posedge cin")) << "9.4.2: '@(posedge cin)'";
  const hldb::Operation *const edge = control->getCondition<hldb::Operation>();
  ASSERT_NE(edge, nullptr) << "9.4.2: the event is an edge";
  EXPECT_EQ(edge->getOpType(), vpiPosedgeOp) << "9.4.2: 'posedge cin'";
  const hldb::Assignment *const assignment = control->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr) << "10.4.2: the controlled statement is an assignment";
  EXPECT_FALSE(assignment->getBlocking()) << "10.4.2: '<=' is a nonblocking assignment";
  EXPECT_EQ(text(assignment->getLhs()), std::string_view("A")) << "10.4.2: the assignment writes A";
  EXPECT_EQ(text(assignment->getRhs()), std::string_view("o")) << "10.4.2: 'A <= o'";
}

// 10.3.2, 11.4.11: line 22, 'assign cout = cin? y : x;'
TEST_F(YosysTestsSatErrorTopTest, TopContinuousAssignment) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: top has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "cout = (cin ? y : x)",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of top, each 'target = value'";
}

// 23.3.2.2: line 24, 'middle u_mid (.x(x),.o(o));' -- the input y of middle is left unconnected.
TEST_F(YosysTestsSatErrorTopTest, TopMiddle) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_mid", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_mid' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_mid' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("middle")) << "23.3.2: u_mid is an instance of middle";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module middle is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_mid has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
  {
    // .x(x)
    const hldb::NamedArgument *const argument = getArgument(instance, "x");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .x is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .x is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("x", module->getNets());
    ASSERT_NE(expected, nullptr) << "'x' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .x connects the net x";
  }
  {
    // .o(o)
    const hldb::NamedArgument *const argument = getArgument(instance, "o");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .o is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .o is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .o connects the net o";
  }
}

// 23.3.2.2: line 25, 'u_rtl inst_u_rtl (.x(x),.o(o));' -- the input y of u_rtl is left
// unconnected.
TEST_F(YosysTestsSatErrorTopTest, TopRtl) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("inst_u_rtl", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst_u_rtl' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'inst_u_rtl' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("u_rtl")) << "23.3.2: inst_u_rtl is an instance of u_rtl";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module u_rtl is defined";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst_u_rtl has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2.2: 2 connections by name";
  {
    // .x(x)
    const hldb::NamedArgument *const argument = getArgument(instance, "x");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .x is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .x is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("x", module->getNets());
    ASSERT_NE(expected, nullptr) << "'x' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .x connects the net x";
  }
  {
    // .o(o)
    const hldb::NamedArgument *const argument = getArgument(instance, "o");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: .o is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .o is a connection by name";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.2: .o connects the net o";
  }
}

// 23.2.2.2: lines 32-37, 'module middle ( input x, input y, output o );'
TEST_F(YosysTestsSatErrorTopTest, MiddlePorts) {
  const hldb::Module *const module = getModule("middle");
  ASSERT_NE(module, nullptr) << "module 'middle' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"x", vpiInput},
      {"y", vpiInput},
      {"o", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 10.3.2, 11.4.3: line 39, 'assign o = x + y;'
TEST_F(YosysTestsSatErrorTopTest, MiddleContinuousAssignment) {
  const hldb::Module *const module = getModule("middle");
  ASSERT_NE(module, nullptr) << "23.2: module 'middle' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: middle has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "o = (x + y)",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of middle, each 'target = value'";
}

// 23.2.2.2: lines 42-47, 'module u_rtl ( input x, input y, output o );'
TEST_F(YosysTestsSatErrorTopTest, RtlPorts) {
  const hldb::Module *const module = getModule("u_rtl");
  ASSERT_NE(module, nullptr) << "module 'u_rtl' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"x", vpiInput},
      {"y", vpiInput},
      {"o", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 10.3.2, 11.4.3: line 49, 'assign o = x + y;'
TEST_F(YosysTestsSatErrorTopTest, RtlContinuousAssignment) {
  const hldb::Module *const module = getModule("u_rtl");
  ASSERT_NE(module, nullptr) << "23.2: module 'u_rtl' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: u_rtl has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "o = (x + y)",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of u_rtl, each 'target = value'";
}

// 10.4.1, 6.5: line 14, 'initial cout = 0;' -- the left-hand side of a procedural assignment shall be a
// variable, and the output cout is a net (it is declared without a data type).
TEST_F(YosysTestsSatErrorTopTest, ReportsIllegalWireLhs) {
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("cout"), 14, 10), nullptr)
      << "10.4.1: the net cout is assigned procedurally";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
