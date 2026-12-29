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

// Tests for tests/YosysTests/simple/share_shr
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: signed registers shifted right, and their testbench.
// Source under test: tests/YosysTests/simple/common.v (59 lines), tests/YosysTests/simple/share_shr/top.v (29
// lines), tests/YosysTests/simple/share_shr/testbench.v (48 lines); the lines checked are quoted with each
// test.
// (The original 'verify' run simulates top.v with testbench.v and common.v, and is compiled here as it is read
// there; the 'falsify' run defines BUG and is expected to fail, and the other runs synthesize top.v with Yosys
// and simulate the result.)
// Checked:
//   - 23.2.2.1, 6.7, 6.8: the ports of top, their redeclaration as variables, and their signedness
//   - 9.2.2, 22.6: the procedures of top, compiled without BUG
//   - 6.7, 6.8: the declarations and initializers of testbench
//   - 23.3.2.2: uut connects top and f_test connects assert_expr by name
//   - 9.2.1, 9.2.2: the procedures of testbench and assert_expr, with their statements
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure
//   - the design compiles without errors

#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/for_stmt.h>
#include <hldb/if_else.h>
#include <hldb/if_stmt.h>
#include <hldb/indexed_part_select.h>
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
#include <hldb/repeat.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsShareShrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "share_shr.hlc"}); }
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
  // The text of an expression: a name, a constant, a bit- or part-select, a call, or an operation on those
  // (binary operations in parentheses, the conditional operator as '(c ? a : b)', concatenations as '{a,b}').
  static std::string text(const hldb::Any *expr) {
    if (expr == nullptr) return "<null>";
    if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return std::string(ref->getName());
    if (const hldb::Constant *const constant = any_cast<hldb::Constant>(expr)) {
      return std::string(constant->getDecompile());
    }
    if (const hldb::BitSelect *const select = any_cast<hldb::BitSelect>(expr)) {
      return text(select->getPrefix()) + "[" + text(select->getIndex()) + "]";
    }
    if (const hldb::IndexedPartSelect *const select = any_cast<hldb::IndexedPartSelect>(expr)) {
      if (select->getRange() == nullptr) return "?";
      const std::string_view kind = (select->getRange()->getIndexedPartSelectType() == vpiPosIndexed) ? " +: " : " -: ";
      return text(select->getPrefix()) + "[" + text(select->getRange()->getBaseExpr()) + std::string(kind) +
             text(select->getRange()->getWidthExpr()) + "]";
    }
    if (const hldb::PartSelect *const select = any_cast<hldb::PartSelect>(expr)) {
      if (select->getRange() == nullptr) return "?";
      return text(select->getPrefix()) + "[" + text(select->getRange()->getLeftExpr()) + ":" +
             text(select->getRange()->getRightExpr()) + "]";
    }
    if (const hldb::TFCall *const call = any_cast<hldb::TFCall>(expr)) return std::string(call->getName()) + args(call);
    const hldb::Operation *const operation = any_cast<hldb::Operation>(expr);
    if ((operation == nullptr) || (operation->getOperands() == nullptr)) return "?";
    std::vector<std::string> operands;
    for (const hldb::Any *const operand : *operation->getOperands()) operands.emplace_back(text(operand));
    const int32_t type = operation->getOpType();
    if ((type == vpiConditionOp) && (operands.size() == 3u)) {
      return "(" + operands[0] + " ? " + operands[1] + " : " + operands[2] + ")";
    }
    if ((type == vpiConcatOp) || (type == vpiMultiConcatOp)) {
      std::string items;
      for (size_t i = (type == vpiMultiConcatOp) ? 1u : 0u; i < operands.size(); ++i) {
        items += (items.empty() ? "" : ",") + operands[i];
      }
      if (type == vpiConcatOp) return "{" + items + "}";
      // The replicated operand of '{n{a,b}}' is itself the concatenation '{a,b}'.
      return "{" + operands[0] + ((operands.size() == 2u) && (items.front() == '{') ? items : "{" + items + "}") + "}";
    }
    static const std::map<int32_t, std::string_view> symbols = {{vpiAddOp, "+"},
                                                                {vpiSubOp, "-"},
                                                                {vpiMultOp, "*"},
                                                                {vpiBitOrOp, "|"},
                                                                {vpiBitAndOp, "&"},
                                                                {vpiBitXorOp, "^"},
                                                                {vpiLogAndOp, "&&"},
                                                                {vpiLogOrOp, "||"},
                                                                {vpiNotOp, "!"},
                                                                {vpiUnaryAndOp, "&"},
                                                                {vpiBitNegOp, "~"},
                                                                {vpiEqOp, "=="},
                                                                {vpiNeqOp, "!="},
                                                                {vpiLShiftOp, "<<"},
                                                                {vpiRShiftOp, ">>"},
                                                                {vpiLtOp, "<"},
                                                                {vpiGtOp, ">"},
                                                                {vpiLeOp, "<="},
                                                                {vpiGeOp, ">="},
                                                                {vpiPowerOp, "**"},
                                                                {vpiMinusOp, "-"},
                                                                {vpiEventOrOp, "or"},
                                                                {vpiPosedgeOp, "posedge "},
                                                                {vpiNegedgeOp, "negedge "},
                                                                {vpiCaseEqOp, "==="},
                                                                {vpiCaseNeqOp, "!=="}};
    const std::map<int32_t, std::string_view>::const_iterator symbol = symbols.find(type);
    if (symbol == symbols.end()) return "?";
    if (operands.size() == 1u) return std::string(symbol->second) + operands[0];
    if (operands.size() == 2u) return "(" + operands[0] + " " + std::string(symbol->second) + " " + operands[1] + ")";
    return "?";
  }

  // The arguments of a call as '(a, b)'; nothing when it has none.
  static std::string args(const hldb::TFCall *call) {
    if ((call->getArguments() == nullptr) || call->getArguments()->empty()) return "";
    std::string out;
    for (const hldb::NamedArgument *const argument : *call->getArguments()) {
      out += (out.empty() ? "(" : ", ") + text(argument->getHighConn());
    }
    return out + ")";
  }

  // An expression without its outer parentheses, for 'if (...)', 'case (...)' and '@(...)'.
  static std::string bare(const hldb::Any *expr) {
    const std::string out = text(expr);
    if ((out.size() < 2u) || (out.front() != '(') || (out.back() != ')')) return out;
    int32_t depth = 0;
    for (size_t i = 0; i + 1u < out.size(); ++i) {
      if (out[i] == '(') ++depth;
      if (out[i] == ')') --depth;
      if (depth == 0) return out;
    }
    return out.substr(1u, out.size() - 2u);
  }

  // The text of a statement, on one line: 'begin a = b; end', 'if (c) x <= 1;', '@(posedge clk) ...', ...
  static std::string stmt(const hldb::Any *s) {
    if (s == nullptr) return "<null>";
    switch (s->getAnyType()) {
      case hldb::AnyType::Begin: {
        const hldb::Begin *const block = any_cast<hldb::Begin>(s);
        std::string out = "begin";
        if (block->getStmts() != nullptr) {
          for (const hldb::Any *const item : *block->getStmts()) out += " " + stmt(item);
        }
        return out + " end";
      }
      case hldb::AnyType::Assignment: {
        const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(s);
        return text(assignment->getLhs()) + (assignment->getBlocking() ? " = " : " <= ") + text(assignment->getRhs()) +
               ";";
      }
      case hldb::AnyType::EventControl: {
        const hldb::EventControl *const control = any_cast<hldb::EventControl>(s);
        const std::string event = control->getIsImplicitControl() ? "@*" : "@(" + bare(control->getCondition()) + ")";
        const hldb::Any *const controlled = control->getStmt();
        if ((controlled == nullptr) || (controlled->getAnyType() == hldb::AnyType::NullStmt)) return event + ";";
        return event + " " + stmt(controlled);
      }
      case hldb::AnyType::DelayControl: {
        const hldb::DelayControl *const control = any_cast<hldb::DelayControl>(s);
        const std::string delay = "#" + text(control->getDelay());
        const hldb::Any *const delayed = control->getStmt();
        if ((delayed == nullptr) || (delayed->getAnyType() == hldb::AnyType::NullStmt)) return delay + ";";
        return delay + " " + stmt(delayed);
      }
      case hldb::AnyType::IfStmt: {
        const hldb::IfStmt *const branch = any_cast<hldb::IfStmt>(s);
        return "if (" + bare(branch->getCondition()) + ") " + stmt(branch->getStmt());
      }
      case hldb::AnyType::IfElse: {
        const hldb::IfElse *const branch = any_cast<hldb::IfElse>(s);
        return "if (" + bare(branch->getCondition()) + ") " + stmt(branch->getStmt()) + " else " +
               stmt(branch->getElseStmt());
      }
      case hldb::AnyType::CaseStmt: {
        const hldb::CaseStmt *const selection = any_cast<hldb::CaseStmt>(s);
        std::string out = (selection->getCaseType() == vpiCaseX)   ? "casex"
                          : (selection->getCaseType() == vpiCaseZ) ? "casez"
                                                                   : "case";
        out += " (" + bare(selection->getCondition()) + ")";
        if (selection->getCaseItems() != nullptr) {
          for (const hldb::CaseItem *const item : *selection->getCaseItems()) {
            std::string labels;
            if (item->getExprs() != nullptr) {
              for (const hldb::Any *const label : *item->getExprs())
                labels += (labels.empty() ? "" : ", ") + text(label);
            }
            out += " " + (labels.empty() ? std::string("default") : labels) + ": " + stmt(item->getStmt());
          }
        }
        return out + " endcase";
      }
      case hldb::AnyType::Repeat: {
        const hldb::Repeat *const loop = any_cast<hldb::Repeat>(s);
        return "repeat (" + bare(loop->getCondition()) + ") " + stmt(loop->getStmt());
      }
      case hldb::AnyType::ForStmt: {
        const hldb::ForStmt *const loop = any_cast<hldb::ForStmt>(s);
        std::string init;
        std::string step;
        if (loop->getForInitStmts() != nullptr) {
          for (const hldb::Any *const item : *loop->getForInitStmts()) init += stmt(item);
        }
        if (loop->getForIncStmts() != nullptr) {
          for (const hldb::Any *const item : *loop->getForIncStmts()) step += stmt(item);
        }
        if (!step.empty() && (step.back() == ';')) step.pop_back();
        return "for (" + init + " " + bare(loop->getCondition()) + "; " + step + ") " + stmt(loop->getStmt());
      }
      default: break;
    }
    if (const hldb::TFCall *const call = any_cast<hldb::TFCall>(s))
      return std::string(call->getName()) + args(call) + ";";
    return "?";
  }

  // An initial or always procedure as 'initial <statement>' or 'always <statement>'.
  static std::string procedure(const hldb::Process *process) {
    const std::string_view kind = (process->getAnyType() == hldb::AnyType::Initial) ? "initial " : "always ";
    return std::string(kind) + stmt(process->getStmt());
  }

  // The parameter overrides of an instance, as written ('#(.NAME(value))'), whether or not it names a definition.
  static const hldb::ParamAssignCollection *overrides(const hldb::RefInstance *instance) {
    const hldb::Typespec *const type = hldb::getTypespec(instance);
    if (const hldb::ModuleTypespec *const module = any_cast<hldb::ModuleTypespec>(type))
      return module->getParamAssigns();
    if (const hldb::UnsupportedTypespec *const named = any_cast<hldb::UnsupportedTypespec>(type)) {
      return named->getParamAssigns();
    }
    return nullptr;
  }
};

// 23.2.2.1: top.v lines 1-6, 'module top ( out, out1, clk, in );'
TEST_F(YosysTestsShareShrTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"out", vpiOutput},
      {"out1", vpiOutput},
      {"clk", vpiInput},
      {"in", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: top.v lines 7-11 -- 'input signed clk, in;' declares wires; the outputs are
// redeclared 'reg signed [7:0]', so they are variables.
TEST_F(YosysTestsShareShrTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clk is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: in is a wire (declared so, or the default net type)";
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
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("out1", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'out1' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: out1 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("out1", module->getNets()), nullptr) << "6.5: out1 is a variable, not a net";
  }
}

// 6.8, 23.2.2.1: top.v lines 9-11 -- every port is declared signed.
TEST_F(YosysTestsShareShrTest, TopSigned) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("out", module->getVariables());
    ASSERT_NE(object, nullptr) << "'out' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'out' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: out is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("out1", module->getVariables());
    ASSERT_NE(object, nullptr) << "'out1' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'out1' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: out1 is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(object, nullptr) << "'clk' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'clk' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: clk is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("in", module->getNets());
    ASSERT_NE(object, nullptr) << "'in' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'in' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: in is signed";
  }
}

// 9.2.2, 22.6: top.v lines 13-27 -- BUG is not defined, so both procedures shift right by one and
// set bit 7 from in.
TEST_F(YosysTestsShareShrTest, TopProcedures) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin out <= (out >> 1); out[7] <= in; end",
      "always @(posedge clk) begin out1 <= (out1 >> 1); out1[7] <= in; end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of top, each with its statements";
}

// 6.7, 6.8: testbench.v lines 2 and 18-19, 'reg clk;', 'reg in = 0;', 'wire [7:0] f;'
TEST_F(YosysTestsShareShrTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("f", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'f' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: f is a wire (declared so, or the default net type)";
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

// 6.8: testbench.v lines 2 and 18 -- 'reg in = 0;'; clk has no initializer.
TEST_F(YosysTestsShareShrTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'in' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: in has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: in is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2.2: testbench.v lines 22-24, 'top uut ( .clk(clk), .in(in), .out(f));' -- out1 is left
// unconnected.
TEST_F(YosysTestsShareShrTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: uut names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("top"))
      << "23.3.2: uut is an instance of top";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("top")) << "23.3.2: uut is bound to top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2: 3 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .in(in)
    const hldb::NamedArgument *const argument = getArgument(instance, "in");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port in";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .in is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("in")) << "23.3.2: the port in connects in";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: in is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("in")) << "23.3.2: in is bound to its declaration";
  }
  {
    // .out(f)
    const hldb::NamedArgument *const argument = getArgument(instance, "out");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port out";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .out is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("f")) << "23.3.2: the port out connects f";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: f is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("f")) << "23.3.2: f is bound to its declaration";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4-29 -- the clock and the toggling of in.
TEST_F(YosysTestsShareShrTest, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin #5 clk = 0; repeat (10000) begin #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
      "always @(posedge clk) begin #3 in <= ~in; end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// 23.3.2.2: testbench.v line 33, 'assert_expr f_test(.clk(clk), .A(f[0]));'
TEST_F(YosysTestsShareShrTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("f_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'f_test' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: f_test names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("assert_expr"))
      << "23.3.2: f_test is an instance of assert_expr";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'f_test' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_expr is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("assert_expr"))
      << "23.3.2: f_test is bound to assert_expr";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: f_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .A(f[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("f[0]")) << "23.3.2: the port A connects f[0]";
  }
}

// 23.2.2.2: testbench.v line 38, 'module assert_expr(input clk, input A);'
TEST_F(YosysTestsShareShrTest, AssertExprPorts) {
  const hldb::Module *const module = getModule("assert_expr");
  ASSERT_NE(module, nullptr) << "module 'assert_expr' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
      {"A", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: 2 ports";
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 9.2.2, 11.4.6: testbench.v lines 39-47 -- the always procedure of assert_expr, with its case equality
// to 1'bZ.
TEST_F(YosysTestsShareShrTest, AssertExprProcedure) {
  const hldb::Module *const module = getModule("assert_expr");
  ASSERT_NE(module, nullptr) << "23.2: module 'assert_expr' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: assert_expr has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin if (A === 1'bZ) begin $display(\"ERROR: ASSERTION FAILED in %m:\", $time"
      ", \" \", A); $stop; end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of assert_expr, each with its statements";
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsShareShrTest, CheckerModules) {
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
    // module assert_X(input clk, input A);
    const hldb::Module *const module = getModule("assert_X");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_X' not found";
    const std::string_view names[] = {"clk", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_X has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_X has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_X";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_X is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_X has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_X has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_X is an always procedure";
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

// The design is legal: common.v, top.v and testbench.v compile without errors. (HLC's
// warnings that the unsigned clk and in of testbench connect to signed ports are advisory and
// not checked.)
TEST_F(YosysTestsShareShrTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0) << "the design is legal";
  EXPECT_EQ(stats.m_syntaxes, 0) << "the design is legal";
  EXPECT_EQ(stats.m_errors, 0) << "the design is legal";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
