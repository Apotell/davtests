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

// Tests for tests/YosysTests/regression/issue_01216
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a keypad scanner whose display source uses an undeclared name.
// Source under test: tests/YosysTests/regression/issue_01216/top.v (86 lines); the lines checked are quoted
// with each test.
// (The original flow synthesizes top.v alone for iCE40 and checks its log; top.v is compiled alone here.)
// Checked:
//   - 23.2.2.1, 6.7, 6.8: the ports and declarations of top and scankey
//   - 10.3.1, 10.3.2: the net declaration assignment and the continuous assignments
//   - 23.3.2.2: sk connects scankey by name
//   - 9.2.2, 12.5: the procedures, with their statements
//   - 6.10: the undeclared displaysave is reported (CompUndefinedVariable)

#include <hlc/Events/EventType.h>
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

class YosysTestsIssue01216Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_01216.hlc"}); }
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

// 23.2.2.1: top.v lines 1-16, 'module top (hz100, pb, ss7, ..., ss0, left, right, red, green,
// blue);'
TEST_F(YosysTestsIssue01216Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"hz100", vpiInput}, {"pb", vpiInput},     {"ss7", vpiOutput}, {"ss6", vpiOutput},   {"ss5", vpiOutput},
      {"ss4", vpiOutput},  {"ss3", vpiOutput},   {"ss2", vpiOutput}, {"ss1", vpiOutput},   {"ss0", vpiOutput},
      {"left", vpiOutput}, {"right", vpiOutput}, {"red", vpiOutput}, {"green", vpiOutput}, {"blue", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 15u) << "23.2.2: 15 ports";
  for (size_t i = 0; i < 15u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: top.v lines 2-27 -- the ports are wires; the regs op, save, entry, nextresult and the
// wires source, key, pressed.
TEST_F(YosysTestsIssue01216Test, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("hz100", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'hz100' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: hz100 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: hz100 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("hz100", module->getVariables()), nullptr)
        << "6.5: hz100 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("pb", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'pb' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: pb is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 21u) << "6.9.1: pb is 21 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("pb", module->getVariables()), nullptr)
        << "6.5: pb is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss7", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss7' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss7 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss7 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss7", module->getVariables()), nullptr)
        << "6.5: ss7 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss6", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss6' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss6 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss6 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss6", module->getVariables()), nullptr)
        << "6.5: ss6 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss5", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss5' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss5 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss5 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss5", module->getVariables()), nullptr)
        << "6.5: ss5 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss4", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss4' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss4 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss4 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss4", module->getVariables()), nullptr)
        << "6.5: ss4 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss3", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss3' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss3 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss3 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss3", module->getVariables()), nullptr)
        << "6.5: ss3 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss2", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss2' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss2 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss2 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss2", module->getVariables()), nullptr)
        << "6.5: ss2 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss1", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss1' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss1 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss1 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss1", module->getVariables()), nullptr)
        << "6.5: ss1 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ss0", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ss0' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ss0 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: ss0 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ss0", module->getVariables()), nullptr)
        << "6.5: ss0 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("left", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'left' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: left is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: left is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("left", module->getVariables()), nullptr)
        << "6.5: left is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("right", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'right' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: right is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: right is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("right", module->getVariables()), nullptr)
        << "6.5: right is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("red", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'red' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: red is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: red is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("red", module->getVariables()), nullptr)
        << "6.5: red is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("green", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'green' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: green is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: green is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("green", module->getVariables()), nullptr)
        << "6.5: green is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("blue", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'blue' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: blue is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: blue is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("blue", module->getVariables()), nullptr)
        << "6.5: blue is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("source", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'source' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: source is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 32u) << "6.9.1: source is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("source", module->getVariables()), nullptr)
        << "6.5: source is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("key", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'key' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: key is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 5u) << "6.9.1: key is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("key", module->getVariables()), nullptr)
        << "6.5: key is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("pressed", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'pressed' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: pressed is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: pressed is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("pressed", module->getVariables()), nullptr)
        << "6.5: pressed is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("op", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'op' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 5u) << "6.9.1: op is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("op", module->getNets()), nullptr) << "6.5: op is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("save", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'save' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: save is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("save", module->getNets()), nullptr) << "6.5: save is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("entry", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'entry' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: entry is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("entry", module->getNets()), nullptr)
        << "6.5: entry is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("nextresult", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'nextresult' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: nextresult is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("nextresult", module->getNets()), nullptr)
        << "6.5: nextresult is a variable, not a net";
  }
}

// 6.7, 10.3.1: top.v line 23, 'wire [31:0] source = displaysave ? save : entry;'
TEST_F(YosysTestsIssue01216Test, TopNetDeclarationAssignment) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::Net *const net = hldb::findByName<hldb::Net>("source", module->getNets());
  ASSERT_NE(net, nullptr) << "6.7: the net source is not declared";
  EXPECT_TRUE(net->getNetDeclAssign()) << "10.3.1: the declaration of source is a net declaration assignment";
  EXPECT_EQ(text(net->getValue()), std::string_view("(displaysave ? save : entry)"))
      << "10.3.1: the declaration assigns (displaysave ? save : entry)";
}

// 10.3.2, 11.4.12: top.v line 24, 'assign {left,right} = source[15:0];'
TEST_F(YosysTestsIssue01216Test, TopContinuousAssignment) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: top has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "{left,right} = source[15:0]",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of top, each 'target = value'";
}

// 23.3.2.2: top.v line 28, 'scankey sk(.clk(hz100), .strobe(pressed), .out(key), .in(pb));'
TEST_F(YosysTestsIssue01216Test, TopInstance) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("sk", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'sk' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: sk names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("scankey"))
      << "23.3.2: sk is an instance of scankey";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'sk' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module scankey is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("scankey")) << "23.3.2: sk is bound to scankey";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: sk has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .clk(hz100)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("hz100")) << "23.3.2: the port clk connects hz100";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: hz100 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("hz100")) << "23.3.2: hz100 is bound to its declaration";
  }
  {
    // .strobe(pressed)
    const hldb::NamedArgument *const argument = getArgument(instance, "strobe");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port strobe";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .strobe is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("pressed")) << "23.3.2: the port strobe connects pressed";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: pressed is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("pressed")) << "23.3.2: pressed is bound to its declaration";
  }
  {
    // .out(key)
    const hldb::NamedArgument *const argument = getArgument(instance, "out");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port out";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .out is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("key")) << "23.3.2: the port out connects key";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: key is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("key")) << "23.3.2: key is bound to its declaration";
  }
  {
    // .in(pb)
    const hldb::NamedArgument *const argument = getArgument(instance, "in");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port in";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .in is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("pb")) << "23.3.2: the port in connects pb";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: pb is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("pb")) << "23.3.2: pb is bound to its declaration";
  }
}

// 9.2.2, 12.5.1: top.v lines 30-48 -- the casez on key and the case on op.
TEST_F(YosysTestsIssue01216Test, TopProcedures) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge pressed) begin casez (key) 5'b0????: begin entry <= {28'b0,key[3:0]}; end 5'b1????:"
      " begin save <= nextresult; op <= key; end endcase end",
      "always @* case (op) 0: nextresult = entry; default: nextresult = save; endcase",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of top, each with its statements";
}

// 6.10: top.v line 23 -- displaysave is never declared, and a name used in an expression is not an
// implicit net.
TEST_F(YosysTestsIssue01216Test, ReportsUndefinedVariable) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("displaysave"), 23, 24), nullptr)
      << "6.10: displaysave at line 23 is not declared";
}

// 23.2.2.1: top.v lines 52-56, 'module scankey(clk, in, out, strobe);'
TEST_F(YosysTestsIssue01216Test, ScankeyPorts) {
  const hldb::Module *const module = getModule("scankey");
  ASSERT_NE(module, nullptr) << "module 'scankey' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
      {"in", vpiInput},
      {"out", vpiOutput},
      {"strobe", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: top.v lines 53-60 -- the wires and 'reg [4:0] highest;', 'reg [1:0] delay;'
TEST_F(YosysTestsIssue01216Test, ScankeyDeclarations) {
  const hldb::Module *const module = getModule("scankey");
  ASSERT_NE(module, nullptr) << "module 'scankey' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clk is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 5u) << "6.9.1: out is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "6.5: out is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("strobe", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'strobe' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: strobe is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: strobe is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("strobe", module->getVariables()), nullptr)
        << "6.5: strobe is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: in is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 21u) << "6.9.1: in is 21 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in", module->getVariables()), nullptr)
        << "6.5: in is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("active", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'active' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: active is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: active is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("active", module->getVariables()), nullptr)
        << "6.5: active is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("highest", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'highest' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 5u) << "6.9.1: highest is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("highest", module->getNets()), nullptr)
        << "6.5: highest is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("delay", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'delay' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 2u) << "6.9.1: delay is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("delay", module->getNets()), nullptr)
        << "6.5: delay is a variable, not a net";
  }
}

// 9.2.2, 11.4.10: top.v lines 61-62, 'always @(posedge clk) delay <= delay<<1 | active;'
TEST_F(YosysTestsIssue01216Test, ScankeyProcedure) {
  const hldb::Module *const module = getModule("scankey");
  ASSERT_NE(module, nullptr) << "23.2: module 'scankey' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: scankey has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) delay <= ((delay << 1) | active);",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of scankey, each with its statements";
}

// 10.3.2, 11.4.11: top.v lines 63-85 -- 'assign strobe = delay[1];' and the chain of
// conditional operators selecting {active,out} from the highest set bit of in.
TEST_F(YosysTestsIssue01216Test, ScankeyContinuousAssignments) {
  const hldb::Module *const module = getModule("scankey");
  ASSERT_NE(module, nullptr) << "23.2: module 'scankey' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: scankey has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "strobe = delay[1]",
      "{active,out} = ((in[20] == 1) ? 6'b110100 : ((in[19] == 1) ? 6'b110011 : ((in[18] == 1) ? 6'b110010 : ((in[17] "
      "== 1) ? 6'b110001 : ((in[16] == 1) ? 6'b110000 : ((in[15] == 1) ? 6'b101111 : ((in[14] == 1) ? 6'b101110 : "
      "((in[13] == 1) ? 6'b101101 : ((in[12] == 1) ? 6'b101100 : ((in[11] == 1) ? 6'b101011 : ((in[10] == 1) ? "
      "6'b101010 : ((in[9] == 1) ? 6'b101001 : ((in[8] == 1) ? 6'b101000 : ((in[7] == 1) ? 6'b100111 : ((in[6] == 1) ? "
      "6'b100110 : ((in[5] == 1) ? 6'b100101 : ((in[4] == 1) ? 6'b100100 : ((in[3] == 1) ? 6'b100011 : ((in[2] == 1) ? "
      "6'b100010 : ((in[1] == 1) ? 6'b100001 : ((in[0] == 1) ? 6'b100000 : 6'b000000)))))))))))))))))))))",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of scankey, each 'target = value'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
