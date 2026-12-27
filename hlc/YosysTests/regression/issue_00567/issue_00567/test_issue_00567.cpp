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

// Tests for tests/YosysTests/regression/issue_00567
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a route-through LUT with unconnected inputs, and its testbench.
// Source under test: tests/YosysTests/regression/common.v (59 lines),
// tests/YosysTests/regression/issue_00567/top.v (13 lines),
// tests/YosysTests/regression/issue_00567/testbench.v (30 lines); the lines checked are quoted with each test.
// (The original flow synthesizes top.v with Yosys and simulates the result with testbench.v and common.v; the
// three files are compiled here, so the testbench has the modules it instantiates.)
// (SB_LUT4 comes from the Yosys iCE40 simulation library, which is not in the tree; its instance is checked as
// written, and HLC's report that it is not defined is not checked.)
// Checked:
//   - 23.2.2.2, 6.7: the ports of top
//   - 5.12: the attribute keep on the port I
//   - 23.3.2.2, 23.10.2.2: the instance LUT as written, with its override and its empty connections
//   - 6.7, 6.8: the declarations and initializers of testbench
//   - 23.3.2: uut connects top by position, b_test connects assert_Z by name
//   - 9.2.1, 9.2.2: the procedures of testbench, with their statements
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/attribute.h>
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
#include <hldb/param_assign.h>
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

class YosysTestsIssue00567Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00567.hlc"}); }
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
        return event + " " + stmt(control->getStmt());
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

// 23.2.2.2: top.v line 2, 'module top( (* keep *) input [3:0] I, output O);'
TEST_F(YosysTestsIssue00567Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"I", vpiInput},
      {"O", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: 2 ports";
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v line 2 -- the ports are nets.
TEST_F(YosysTestsIssue00567Test, TopNets) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("I", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'I' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: I is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: I is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("I", module->getVariables()), nullptr)
        << "6.5: I is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("O", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'O' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: O is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: O is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("O", module->getVariables()), nullptr)
        << "6.5: O is a net, not a variable";
  }
}

// 5.12: top.v line 2, '(* keep *) input [3:0] I' -- an attribute with no value, on the port declaration
TEST_F(YosysTestsIssue00567Test, TopKeepAttribute) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("I", module->getPorts());
  ASSERT_NE(port, nullptr) << "23.2.2: port 'I' not found";
  const hldb::Net *const net = hldb::findByName<hldb::Net>("I", module->getNets());
  const hldb::Attribute *attribute = hldb::findByName<hldb::Attribute>("keep", port->getAttributes());
  if ((attribute == nullptr) && (net != nullptr))
    attribute = hldb::findByName<hldb::Attribute>("keep", net->getAttributes());
  ASSERT_NE(attribute, nullptr) << "5.12: the attribute keep of I is not attached to it";
  EXPECT_EQ(hldb::findByName<hldb::Attribute>("keep", module->getAttributes()), nullptr)
      << "5.12: keep applies to the port declaration, not to the module";
}

// 23.3.2.2, 23.10.2.2: top.v lines 4-12, 'SB_LUT4 #( .LUT_INIT(16'b0100000000000000) ) LUT ( .I0(), .I1(I[1]), .I2(),
// .I3(), .O(O) );' -- SB_LUT4 is not compiled; '.I0()' leaves I0 unconnected.
TEST_F(YosysTestsIssue00567Test, TopLut) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("LUT", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'LUT' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: LUT names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_LUT4"))
      << "23.3.2: LUT is an instance of SB_LUT4";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: LUT has no parameter override";
  ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: LUT overrides 1 parameter";
  {
    // #(.LUT_INIT(16'b0100000000000000))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "LUT_INIT") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: LUT overrides LUT_INIT";
    EXPECT_EQ(text(found->getRhs()), std::string_view("16'b0100000000000000"))
        << "23.10.2.2: .LUT_INIT(16'b0100000000000000)";
  }
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: LUT has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2: 5 connections by name";
  {
    // .I0()
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(argument->getHighConn(), nullptr) << "23.3.2.2: .I0() leaves I0 unconnected";
  }
  {
    // .I1(I[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I[1]")) << "23.3.2: the port I1 connects I[1]";
  }
  {
    // .I2()
    const hldb::NamedArgument *const argument = getArgument(instance, "I2");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I2";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I2 is a connection by name";
    EXPECT_EQ(argument->getHighConn(), nullptr) << "23.3.2.2: .I2() leaves I2 unconnected";
  }
  {
    // .I3()
    const hldb::NamedArgument *const argument = getArgument(instance, "I3");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I3";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I3 is a connection by name";
    EXPECT_EQ(argument->getHighConn(), nullptr) << "23.3.2.2: .I3() leaves I3 unconnected";
  }
  {
    // .O(O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("O")) << "23.3.2: the port O connects O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("O")) << "23.3.2: O is bound to its declaration";
  }
}

// 6.7, 6.8: testbench.v lines 2 and 17-18, 'reg clk;', 'reg [3:0] i = 0;', 'wire b;' -- the declarations of testbench.
TEST_F(YosysTestsIssue00567Test, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b", module->getVariables()), nullptr)
        << "6.5: b is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("i", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'i' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: i is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("i", module->getNets()), nullptr) << "6.5: i is a variable, not a net";
  }
}

// 6.8: testbench.v lines 2 and 17 -- the variables declared with an initial value.
TEST_F(YosysTestsIssue00567Test, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("i", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'i' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: i has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: i is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2: testbench.v line 26, 'top uut (i,b);'
TEST_F(YosysTestsIssue00567Test, TestbenchUut) {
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
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by position";
  {
    // i (to I)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(0);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 0 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 0 has no port";
    EXPECT_EQ(low->getName(), std::string_view("I")) << "23.3.2.1: position 0 is the port I";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("i")) << "23.3.2: the port I connects i";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: i is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("i")) << "23.3.2: i is bound to its declaration";
  }
  {
    // b (to O)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 1 has no port";
    EXPECT_EQ(low->getName(), std::string_view("O")) << "23.3.2.1: position 1 is the port O";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b")) << "23.3.2: the port O connects b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b")) << "23.3.2: b is bound to its declaration";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4-15 and 20-23 -- the procedures of testbench, with their statements.
TEST_F(YosysTestsIssue00567Test, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin $dumpfile(\"testbench.vcd\"); $dumpvars(0, testbench); #0 clk = 0; repeat (10000) begi"
      "n #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
      "always @(posedge clk) begin i = (i + 1); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// 23.3.2.2: testbench.v line 28, 'assert_Z b_test(.clk(clk), .A(b));'
TEST_F(YosysTestsIssue00567Test, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("b_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'b_test' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: b_test names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("assert_Z"))
      << "23.3.2: b_test is an instance of assert_Z";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'b_test' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_Z is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("assert_Z")) << "23.3.2: b_test is bound to assert_Z";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: b_test has no connection";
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
    // .A(b)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b")) << "23.3.2: the port A connects b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b")) << "23.3.2: b is bound to its declaration";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsIssue00567Test, CheckerModules) {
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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
