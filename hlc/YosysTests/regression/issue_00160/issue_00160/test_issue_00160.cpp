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

// Tests for tests/YosysTests/regression/issue_00160
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a 2-bit adder and register built from iCE40 cells, and its testbench.
// Source under test: tests/YosysTests/regression/common.v (59 lines),
// tests/YosysTests/regression/issue_00160/top.v (29 lines),
// tests/YosysTests/regression/issue_00160/testbench.v (35 lines); the lines checked are quoted with each test.
// (The original flow synthesizes top.v with Yosys and simulates the result with testbench.v and common.v; the
// three files are compiled here, so the testbench has the modules it instantiates.)
// (The iCE40 cells SB_LUT4, SB_CARRY and SB_DFFE come from the Yosys iCE40 simulation library, which is not in
// the tree; their instances are checked as written, and HLC's reports that they are not defined are not
// checked.)
// Checked:
//   - 23.2.2.2, 6.7: the ports and nets of Add2, Register2CE and top
//   - 23.3.2.2, 23.10.2.2: the cell instances of Add2 and Register2CE as written, with their LUT_INIT overrides
//   - 23.3.2.2: inst0 and inst1 of top connect Add2 and Register2CE by name
//   - 10.3.2: the continuous assignments of Add2, Register2CE and top
//   - 6.7, 6.8: the declarations and initializers of testbench
//   - 23.3.2: uut connects top by name; check_output connects assert_X by position
//   - 9.2.1, 9.2.2: the initial and always procedures of testbench, with their statements
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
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

class YosysTestsIssue00160Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00160.hlc"}); }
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

// 23.2.2.2: top.v line 1, 'module Add2 (input [1:0] I0, input [1:0] I1, output [1:0] O);'
TEST_F(YosysTestsIssue00160Test, Add2Ports) {
  const hldb::Module *const module = getModule("Add2");
  ASSERT_NE(module, nullptr) << "module 'Add2' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"I0", vpiInput},
      {"I1", vpiInput},
      {"O", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v lines 1-5 -- the ports and the wires inst0_O, inst1_CO, inst2_O, inst3_CO.
TEST_F(YosysTestsIssue00160Test, Add2Nets) {
  const hldb::Module *const module = getModule("Add2");
  ASSERT_NE(module, nullptr) << "module 'Add2' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("I0", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'I0' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: I0 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: I0 is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("I0", module->getVariables()), nullptr)
        << "6.5: I0 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("I1", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'I1' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: I1 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: I1 is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("I1", module->getVariables()), nullptr)
        << "6.5: I1 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("O", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'O' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: O is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: O is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("O", module->getVariables()), nullptr)
        << "6.5: O is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst0_O", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst0_O' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst0_O is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: inst0_O is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst0_O", module->getVariables()), nullptr)
        << "6.5: inst0_O is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst1_CO", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst1_CO' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst1_CO is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: inst1_CO is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst1_CO", module->getVariables()), nullptr)
        << "6.5: inst1_CO is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst2_O", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst2_O' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst2_O is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: inst2_O is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst2_O", module->getVariables()), nullptr)
        << "6.5: inst2_O is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst3_CO", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst3_CO' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst3_CO is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: inst3_CO is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst3_CO", module->getVariables()), nullptr)
        << "6.5: inst3_CO is a net, not a variable";
  }
}

// 23.3.2.2, 23.10.2.2: top.v line 6, 'SB_LUT4 #(.LUT_INIT(16'hC33C)) inst0 (.I0(1'b0), .I1(I0[0]), .I2(I1[0]),
// .I3(1'b0), .O(inst0_O));' -- SB_LUT4 is not compiled
TEST_F(YosysTestsIssue00160Test, Add2Inst0) {
  const hldb::Module *const module = getModule("Add2");
  ASSERT_NE(module, nullptr) << "23.2: module 'Add2' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst0", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst0' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst0 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_LUT4"))
      << "23.3.2: inst0 is an instance of SB_LUT4";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: inst0 has no parameter override";
  ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: inst0 overrides 1 parameter";
  {
    // #(.LUT_INIT(16'hC33C))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "LUT_INIT") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: inst0 overrides LUT_INIT";
    EXPECT_EQ(text(found->getRhs()), std::string_view("16'hC33C")) << "23.10.2.2: .LUT_INIT(16'hC33C)";
  }
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst0 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2: 5 connections by name";
  {
    // .I0(1'b0)
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("1'b0")) << "23.3.2: the port I0 connects 1'b0";
  }
  {
    // .I1(I0[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I0[0]")) << "23.3.2: the port I1 connects I0[0]";
  }
  {
    // .I2(I1[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "I2");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I2";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I2 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I1[0]")) << "23.3.2: the port I2 connects I1[0]";
  }
  {
    // .I3(1'b0)
    const hldb::NamedArgument *const argument = getArgument(instance, "I3");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I3";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I3 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("1'b0")) << "23.3.2: the port I3 connects 1'b0";
  }
  {
    // .O(inst0_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst0_O")) << "23.3.2: the port O connects inst0_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst0_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst0_O")) << "23.3.2: inst0_O is bound to its declaration";
  }
}

// 23.3.2.2: top.v line 7, 'SB_CARRY inst1 (.I0(I0[0]), .I1(I1[0]), .CI(1'b0), .CO(inst1_CO));' -- SB_CARRY is not
// compiled
TEST_F(YosysTestsIssue00160Test, Add2Inst1) {
  const hldb::Module *const module = getModule("Add2");
  ASSERT_NE(module, nullptr) << "23.2: module 'Add2' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst1", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst1' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst1 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_CARRY"))
      << "23.3.2: inst1 is an instance of SB_CARRY";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst1 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .I0(I0[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I0[0]")) << "23.3.2: the port I0 connects I0[0]";
  }
  {
    // .I1(I1[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I1[0]")) << "23.3.2: the port I1 connects I1[0]";
  }
  {
    // .CI(1'b0)
    const hldb::NamedArgument *const argument = getArgument(instance, "CI");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CI";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CI is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("1'b0")) << "23.3.2: the port CI connects 1'b0";
  }
  {
    // .CO(inst1_CO)
    const hldb::NamedArgument *const argument = getArgument(instance, "CO");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CO";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CO is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst1_CO")) << "23.3.2: the port CO connects inst1_CO";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst1_CO is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst1_CO")) << "23.3.2: inst1_CO is bound to its declaration";
  }
}

// 23.3.2.2, 23.10.2.2: top.v line 8, 'SB_LUT4 #(.LUT_INIT(16'hC33C)) inst2 (.I0(1'b0), .I1(I0[1]), .I2(I1[1]),
// .I3(inst1_CO), .O(inst2_O));' -- SB_LUT4 is not compiled
TEST_F(YosysTestsIssue00160Test, Add2Inst2) {
  const hldb::Module *const module = getModule("Add2");
  ASSERT_NE(module, nullptr) << "23.2: module 'Add2' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst2", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst2' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst2 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_LUT4"))
      << "23.3.2: inst2 is an instance of SB_LUT4";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: inst2 has no parameter override";
  ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: inst2 overrides 1 parameter";
  {
    // #(.LUT_INIT(16'hC33C))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "LUT_INIT") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: inst2 overrides LUT_INIT";
    EXPECT_EQ(text(found->getRhs()), std::string_view("16'hC33C")) << "23.10.2.2: .LUT_INIT(16'hC33C)";
  }
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst2 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2: 5 connections by name";
  {
    // .I0(1'b0)
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("1'b0")) << "23.3.2: the port I0 connects 1'b0";
  }
  {
    // .I1(I0[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I0[1]")) << "23.3.2: the port I1 connects I0[1]";
  }
  {
    // .I2(I1[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "I2");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I2";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I2 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I1[1]")) << "23.3.2: the port I2 connects I1[1]";
  }
  {
    // .I3(inst1_CO)
    const hldb::NamedArgument *const argument = getArgument(instance, "I3");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I3";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I3 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst1_CO")) << "23.3.2: the port I3 connects inst1_CO";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst1_CO is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst1_CO")) << "23.3.2: inst1_CO is bound to its declaration";
  }
  {
    // .O(inst2_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst2_O")) << "23.3.2: the port O connects inst2_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst2_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst2_O")) << "23.3.2: inst2_O is bound to its declaration";
  }
}

// 23.3.2.2: top.v line 9, 'SB_CARRY inst3 (.I0(I0[1]), .I1(I1[1]), .CI(inst1_CO), .CO(inst3_CO));' -- SB_CARRY is not
// compiled
TEST_F(YosysTestsIssue00160Test, Add2Inst3) {
  const hldb::Module *const module = getModule("Add2");
  ASSERT_NE(module, nullptr) << "23.2: module 'Add2' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst3", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst3' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst3 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_CARRY"))
      << "23.3.2: inst3 is an instance of SB_CARRY";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst3 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .I0(I0[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I0[1]")) << "23.3.2: the port I0 connects I0[1]";
  }
  {
    // .I1(I1[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I1[1]")) << "23.3.2: the port I1 connects I1[1]";
  }
  {
    // .CI(inst1_CO)
    const hldb::NamedArgument *const argument = getArgument(instance, "CI");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CI";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CI is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst1_CO")) << "23.3.2: the port CI connects inst1_CO";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst1_CO is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst1_CO")) << "23.3.2: inst1_CO is bound to its declaration";
  }
  {
    // .CO(inst3_CO)
    const hldb::NamedArgument *const argument = getArgument(instance, "CO");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CO";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CO is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst3_CO")) << "23.3.2: the port CO connects inst3_CO";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst3_CO is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst3_CO")) << "23.3.2: inst3_CO is bound to its declaration";
  }
}

// 10.3.2, 11.4.12: top.v line 10, 'assign O = {inst2_O,inst0_O};'
TEST_F(YosysTestsIssue00160Test, Add2ContinuousAssignment) {
  const hldb::Module *const module = getModule("Add2");
  ASSERT_NE(module, nullptr) << "23.2: module 'Add2' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: Add2 has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "O = {inst2_O,inst0_O}",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of Add2, each 'target = value'";
}

// 23.2.2.2: top.v line 13, 'module Register2CE (input [1:0] I, output [1:0] O, input  CLK, input  CE);'
TEST_F(YosysTestsIssue00160Test, Register2CEPorts) {
  const hldb::Module *const module = getModule("Register2CE");
  ASSERT_NE(module, nullptr) << "module 'Register2CE' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"I", vpiInput},
      {"O", vpiOutput},
      {"CLK", vpiInput},
      {"CE", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v lines 13-15 -- the ports and the wires inst0_Q, inst1_Q.
TEST_F(YosysTestsIssue00160Test, Register2CENets) {
  const hldb::Module *const module = getModule("Register2CE");
  ASSERT_NE(module, nullptr) << "module 'Register2CE' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("I", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'I' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: I is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: I is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("I", module->getVariables()), nullptr)
        << "6.5: I is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("O", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'O' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: O is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: O is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("O", module->getVariables()), nullptr)
        << "6.5: O is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("CLK", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'CLK' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: CLK is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: CLK is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("CLK", module->getVariables()), nullptr)
        << "6.5: CLK is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("CE", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'CE' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: CE is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: CE is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("CE", module->getVariables()), nullptr)
        << "6.5: CE is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst0_Q", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst0_Q' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst0_Q is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: inst0_Q is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst0_Q", module->getVariables()), nullptr)
        << "6.5: inst0_Q is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst1_Q", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst1_Q' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst1_Q is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: inst1_Q is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst1_Q", module->getVariables()), nullptr)
        << "6.5: inst1_Q is a net, not a variable";
  }
}

// 23.3.2.2: top.v line 18, 'SB_DFFE inst0 (.C(CLK), .E(CE), .D(I[0]), .Q(inst0_Q));' -- SB_DFFE is not compiled
TEST_F(YosysTestsIssue00160Test, Register2CEInst0) {
  const hldb::Module *const module = getModule("Register2CE");
  ASSERT_NE(module, nullptr) << "23.2: module 'Register2CE' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst0", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst0' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst0 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_DFFE"))
      << "23.3.2: inst0 is an instance of SB_DFFE";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst0 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .C(CLK)
    const hldb::NamedArgument *const argument = getArgument(instance, "C");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port C";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .C is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("CLK")) << "23.3.2: the port C connects CLK";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: CLK is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("CLK")) << "23.3.2: CLK is bound to its declaration";
  }
  {
    // .E(CE)
    const hldb::NamedArgument *const argument = getArgument(instance, "E");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port E";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .E is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("CE")) << "23.3.2: the port E connects CE";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: CE is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("CE")) << "23.3.2: CE is bound to its declaration";
  }
  {
    // .D(I[0])
    const hldb::NamedArgument *const argument = getArgument(instance, "D");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port D";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I[0]")) << "23.3.2: the port D connects I[0]";
  }
  {
    // .Q(inst0_Q)
    const hldb::NamedArgument *const argument = getArgument(instance, "Q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port Q";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .Q is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst0_Q")) << "23.3.2: the port Q connects inst0_Q";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst0_Q is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst0_Q")) << "23.3.2: inst0_Q is bound to its declaration";
  }
}

// 23.3.2.2: top.v line 19, 'SB_DFFE inst1 (.C(CLK), .E(CE), .D(I[1]), .Q(inst1_Q));' -- SB_DFFE is not compiled
TEST_F(YosysTestsIssue00160Test, Register2CEInst1) {
  const hldb::Module *const module = getModule("Register2CE");
  ASSERT_NE(module, nullptr) << "23.2: module 'Register2CE' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst1", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst1' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst1 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_DFFE"))
      << "23.3.2: inst1 is an instance of SB_DFFE";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst1 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .C(CLK)
    const hldb::NamedArgument *const argument = getArgument(instance, "C");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port C";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .C is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("CLK")) << "23.3.2: the port C connects CLK";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: CLK is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("CLK")) << "23.3.2: CLK is bound to its declaration";
  }
  {
    // .E(CE)
    const hldb::NamedArgument *const argument = getArgument(instance, "E");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port E";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .E is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("CE")) << "23.3.2: the port E connects CE";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: CE is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("CE")) << "23.3.2: CE is bound to its declaration";
  }
  {
    // .D(I[1])
    const hldb::NamedArgument *const argument = getArgument(instance, "D");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port D";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("I[1]")) << "23.3.2: the port D connects I[1]";
  }
  {
    // .Q(inst1_Q)
    const hldb::NamedArgument *const argument = getArgument(instance, "Q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port Q";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .Q is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst1_Q")) << "23.3.2: the port Q connects inst1_Q";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst1_Q is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst1_Q")) << "23.3.2: inst1_Q is bound to its declaration";
  }
}

// 10.3.2, 11.4.12: top.v line 20, 'assign O = {inst1_Q,inst0_Q};'
TEST_F(YosysTestsIssue00160Test, Register2CEContinuousAssignment) {
  const hldb::Module *const module = getModule("Register2CE");
  ASSERT_NE(module, nullptr) << "23.2: module 'Register2CE' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: Register2CE has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "O = {inst1_Q,inst0_Q}",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of Register2CE, each 'target = value'";
}

// 23.2.2.2: top.v line 23, 'module top (input  CLKIN, input  A, input  CE, output  D1);'
TEST_F(YosysTestsIssue00160Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"CLKIN", vpiInput},
      {"A", vpiInput},
      {"CE", vpiInput},
      {"D1", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v lines 23-25 -- the ports and 'wire [1:0] inst0_O;', 'wire [1:0] inst1_O;'
TEST_F(YosysTestsIssue00160Test, TopNets) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("CLKIN", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'CLKIN' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: CLKIN is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: CLKIN is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("CLKIN", module->getVariables()), nullptr)
        << "6.5: CLKIN is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: A is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: A is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("CE", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'CE' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: CE is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: CE is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("CE", module->getVariables()), nullptr)
        << "6.5: CE is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("D1", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'D1' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: D1 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: D1 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("D1", module->getVariables()), nullptr)
        << "6.5: D1 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst0_O", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst0_O' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst0_O is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: inst0_O is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst0_O", module->getVariables()), nullptr)
        << "6.5: inst0_O is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("inst1_O", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'inst1_O' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: inst1_O is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: inst1_O is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("inst1_O", module->getVariables()), nullptr)
        << "6.5: inst1_O is a net, not a variable";
  }
}

// 23.3.2.2: top.v line 26, 'Add2 inst0 (.I0(inst1_O), .I1({1'b0,1'b1}), .O(inst0_O));'
TEST_F(YosysTestsIssue00160Test, TopInst0) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst0", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst0' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst0 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("Add2"))
      << "23.3.2: inst0 is an instance of Add2";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'inst0' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module Add2 is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("Add2")) << "23.3.2: inst0 is bound to Add2";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst0 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2: 3 connections by name";
  {
    // .I0(inst1_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst1_O")) << "23.3.2: the port I0 connects inst1_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst1_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst1_O")) << "23.3.2: inst1_O is bound to its declaration";
  }
  {
    // .I1({1'b0,1'b1})
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("{1'b0,1'b1}"))
        << "23.3.2: the port I1 connects {1'b0,1'b1}";
  }
  {
    // .O(inst0_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst0_O")) << "23.3.2: the port O connects inst0_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst0_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst0_O")) << "23.3.2: inst0_O is bound to its declaration";
  }
}

// 23.3.2.2: top.v line 27, 'Register2CE inst1 (.I(inst0_O), .O(inst1_O), .CLK(CLKIN), .CE(CE));'
TEST_F(YosysTestsIssue00160Test, TopInst1) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst1", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst1' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst1 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("Register2CE"))
      << "23.3.2: inst1 is an instance of Register2CE";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'inst1' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module Register2CE is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("Register2CE"))
      << "23.3.2: inst1 is bound to Register2CE";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst1 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .I(inst0_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "I");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst0_O")) << "23.3.2: the port I connects inst0_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst0_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst0_O")) << "23.3.2: inst0_O is bound to its declaration";
  }
  {
    // .O(inst1_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst1_O")) << "23.3.2: the port O connects inst1_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst1_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst1_O")) << "23.3.2: inst1_O is bound to its declaration";
  }
  {
    // .CLK(CLKIN)
    const hldb::NamedArgument *const argument = getArgument(instance, "CLK");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CLK";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CLK is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("CLKIN")) << "23.3.2: the port CLK connects CLKIN";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: CLKIN is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("CLKIN")) << "23.3.2: CLKIN is bound to its declaration";
  }
  {
    // .CE(CE)
    const hldb::NamedArgument *const argument = getArgument(instance, "CE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CE";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CE is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("CE")) << "23.3.2: the port CE connects CE";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: CE is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("CE")) << "23.3.2: CE is bound to its declaration";
  }
}

// 10.3.2: top.v line 28, 'assign D1 = inst1_O[1];'
TEST_F(YosysTestsIssue00160Test, TopContinuousAssignment) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: top has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "D1 = inst1_O[1]",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of top, each 'target = value'";
}

// 6.7, 6.8: testbench.v lines 2 and 17-19, 'reg clk;', 'reg a = 0;', 'reg ce = 1;', 'wire d;' -- the declarations of
// testbench.
TEST_F(YosysTestsIssue00160Test, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("d", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'd' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: d is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: d is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("d", module->getVariables()), nullptr)
        << "6.5: d is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: a is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("a", module->getNets()), nullptr) << "6.5: a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("ce", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'ce' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: ce is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("ce", module->getNets()), nullptr) << "6.5: ce is a variable, not a net";
  }
}

// 6.8: testbench.v lines 2 and 17-18 -- the variables declared with an initial value.
TEST_F(YosysTestsIssue00160Test, TestbenchInitializers) {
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
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("ce", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'ce' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: ce has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: ce is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2: testbench.v lines 26-31, 'top uut ( .CLKIN(clk), .A (a ), .CE (ce), .D1 (d) );'
TEST_F(YosysTestsIssue00160Test, TestbenchUut) {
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
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .CLKIN(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "CLKIN");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CLKIN";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CLKIN is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port CLKIN connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .A(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2: the port A connects a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("a")) << "23.3.2: a is bound to its declaration";
  }
  {
    // .CE(ce)
    const hldb::NamedArgument *const argument = getArgument(instance, "CE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CE";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CE is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("ce")) << "23.3.2: the port CE connects ce";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: ce is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("ce")) << "23.3.2: ce is bound to its declaration";
  }
  {
    // .D1(d)
    const hldb::NamedArgument *const argument = getArgument(instance, "D1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port D1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("d")) << "23.3.2: the port D1 connects d";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: d is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("d")) << "23.3.2: d is bound to its declaration";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4-15 and 21-24 -- the procedures of testbench, with their statements.
TEST_F(YosysTestsIssue00160Test, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin #0 clk = 0; repeat (10000) begin #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
      "always @(posedge clk) begin a = (a + 1); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// 23.3.2.1: testbench.v line 33, 'assert_X check_output(clk,d);'
TEST_F(YosysTestsIssue00160Test, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("check_output", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'check_output' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: check_output names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("assert_X"))
      << "23.3.2: check_output is an instance of assert_X";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'check_output' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_X is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("assert_X"))
      << "23.3.2: check_output is bound to assert_X";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: check_output has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by position";
  {
    // clk (to clk)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(0);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 0 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 0 has no port";
    EXPECT_EQ(low->getName(), std::string_view("clk")) << "23.3.2.1: position 0 is the port clk";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // d (to A)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 1 has no port";
    EXPECT_EQ(low->getName(), std::string_view("A")) << "23.3.2.1: position 1 is the port A";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("d")) << "23.3.2: the port A connects d";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: d is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("d")) << "23.3.2: d is bound to its declaration";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsIssue00160Test, CheckerModules) {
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
