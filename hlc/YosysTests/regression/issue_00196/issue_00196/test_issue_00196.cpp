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

// Tests for tests/YosysTests/regression/issue_00196
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a three-phase generator built on GreenPAK cells.
// Source under test: tests/YosysTests/regression/issue_00196/top.v (62 lines); the lines checked are quoted
// with each test.
// (The original flow runs Yosys on top.v alone and expects it to stop with an error before anything is
// simulated; top.v is compiled alone here, as it is read there.)
// (GP_LFOSC and GP_POR come from the Yosys GreenPAK simulation library, which is not in the tree; their
// instances are checked as written, and HLC's reports that they are not defined are not checked. The original
// flow fails because Yosys does not map an edge of the vector divcnt; in SystemVerilog the edge is detected on
// its LSB (9.4.2), and the file is legal.)
// Checked:
//   - 23.2.2.1: the outputs of top, declared after the list of ports
//   - 5.12: the LOC attribute of each output
//   - 6.7, 6.8: the nets and variables of top; divcnt initialized to DIVIDER
//   - 6.20.4: the local parameter DIVIDER
//   - 23.3.2.2, 23.10.2.2: the instances osc and por as written, with the overrides of osc
//   - 9.2.2, 9.4.2: the three always procedures, with their statements
//   - 10.3.2: the two continuous assignments to concatenations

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
#include <hldb/parameter.h>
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

class YosysTestsIssue00196Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00196.hlc"}); }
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

// 23.2.2.1: top.v lines 1-8, 'module top(p1h, p1l, p2h, p2l, p3h, p3l);' and 'output p1h;' ...
TEST_F(YosysTestsIssue00196Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"p1h", vpiOutput}, {"p1l", vpiOutput}, {"p2h", vpiOutput},
      {"p2l", vpiOutput}, {"p3h", vpiOutput}, {"p3l", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 6u) << "23.2.2: 6 ports";
  for (size_t i = 0; i < 6u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 5.12: top.v lines 3-8, '(* LOC="P3" *) output p1h;' .. '(* LOC="P8" *) output p3l;' -- each
// attribute applies to the declaration it precedes.
TEST_F(YosysTestsIssue00196Test, TopPortAttributes) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  struct Expected {
    std::string_view m_port;
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"p1h", "LOC", "\"P3\""}, {"p1l", "LOC", "\"P4\""}, {"p2h", "LOC", "\"P5\""},
      {"p2l", "LOC", "\"P6\""}, {"p3h", "LOC", "\"P7\""}, {"p3l", "LOC", "\"P8\""},
  };
  for (const Expected &e : expected) {
    const hldb::Port *const port = hldb::findByName<hldb::Port>(e.m_port, module->getPorts());
    ASSERT_NE(port, nullptr) << "23.2.2: port '" << e.m_port << "' not found";
    const hldb::Net *const net = hldb::findByName<hldb::Net>(e.m_port, module->getNets());
    const hldb::Attribute *attribute = hldb::findByName<hldb::Attribute>(e.m_name, port->getAttributes());
    if ((attribute == nullptr) && (net != nullptr)) {
      attribute = hldb::findByName<hldb::Attribute>(e.m_name, net->getAttributes());
    }
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of " << e.m_port
                                  << " is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: (* " << e.m_name << " = " << e.m_value << " *)";
  }
}

// 6.7, 6.8: top.v lines 3-10, 19, 26, 31, 45 and 58 -- the outputs and wires are nets, divcnt,
// state and phases variables.
TEST_F(YosysTestsIssue00196Test, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p1h", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p1h' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p1h is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p1h is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p1h", module->getVariables()), nullptr)
        << "6.5: p1h is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p1l", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p1l' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p1l is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p1l is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p1l", module->getVariables()), nullptr)
        << "6.5: p1l is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p2h", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p2h' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p2h is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p2h is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p2h", module->getVariables()), nullptr)
        << "6.5: p2h is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p2l", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p2l' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p2l is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p2l is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p2l", module->getVariables()), nullptr)
        << "6.5: p2l is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p3h", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p3h' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p3h is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p3h is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p3h", module->getVariables()), nullptr)
        << "6.5: p3h is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p3l", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p3l' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p3l is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p3l is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p3l", module->getVariables()), nullptr)
        << "6.5: p3l is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clk is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("reset", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'reset' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: reset is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: reset is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("reset", module->getVariables()), nullptr)
        << "6.5: reset is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p1i", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p1i' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p1i is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p1i is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p1i", module->getVariables()), nullptr)
        << "6.5: p1i is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p2i", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p2i' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p2i is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p2i is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p2i", module->getVariables()), nullptr)
        << "6.5: p2i is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p3i", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p3i' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p3i is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: p3i is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p3i", module->getVariables()), nullptr)
        << "6.5: p3i is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("divcnt", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'divcnt' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 14u) << "6.9.1: divcnt is 14 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("divcnt", module->getNets()), nullptr)
        << "6.5: divcnt is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("state", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'state' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 3u) << "6.9.1: state is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("state", module->getNets()), nullptr)
        << "6.5: state is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("phases", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'phases' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 6u) << "6.9.1: phases is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("phases", module->getNets()), nullptr)
        << "6.5: phases is a variable, not a net";
  }
}

// 6.20.4: top.v line 18, 'localparam DIVIDER = 1;'
TEST_F(YosysTestsIssue00196Test, TopLocalParameter) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"DIVIDER", "1"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_TRUE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 6.8: top.v line 19, 'reg [13:0] divcnt = DIVIDER;'
TEST_F(YosysTestsIssue00196Test, TopDivcntInitializer) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::Variable *const divcnt = hldb::findByName<hldb::Variable>("divcnt", module->getVariables());
  ASSERT_NE(divcnt, nullptr) << "6.8: variable 'divcnt' not found";
  EXPECT_EQ(text(divcnt->getExpr()), std::string_view("DIVIDER")) << "6.8: divcnt is initialized to DIVIDER";
  const hldb::Parameter *const divider = hldb::getActual<hldb::Parameter>(divcnt->getExpr());
  ASSERT_NE(divider, nullptr) << "6.20.4: DIVIDER is not bound to the local parameter";
  EXPECT_EQ(divider->getName(), std::string_view("DIVIDER")) << "6.20.4: the initializer names DIVIDER";
}

// 23.3.2.2, 23.10.2.2: top.v lines 11-16, 'GP_LFOSC #( .AUTO_PWRDN(0), .OUT_DIV(1) ) osc ( .CLKOUT(clk) );' -- GP_LFOSC
// is not compiled
TEST_F(YosysTestsIssue00196Test, TopOsc) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("osc", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'osc' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: osc names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("GP_LFOSC"))
      << "23.3.2: osc is an instance of GP_LFOSC";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: osc has no parameter override";
  ASSERT_EQ(assigns->size(), 2u) << "23.10.2.2: osc overrides 2 parameters";
  {
    // #(.AUTO_PWRDN(0))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "AUTO_PWRDN") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: osc overrides AUTO_PWRDN";
    EXPECT_EQ(text(found->getRhs()), std::string_view("0")) << "23.10.2.2: .AUTO_PWRDN(0)";
  }
  {
    // #(.OUT_DIV(1))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "OUT_DIV") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: osc overrides OUT_DIV";
    EXPECT_EQ(text(found->getRhs()), std::string_view("1")) << "23.10.2.2: .OUT_DIV(1)";
  }
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: osc has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 1u) << "23.3.2: 1 connections by name";
  {
    // .CLKOUT(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "CLKOUT");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CLKOUT";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CLKOUT is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port CLKOUT connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
}

// 23.3.2.2: top.v lines 27-29, 'GP_POR por( .RST_DONE(reset) );' -- GP_POR is not compiled
TEST_F(YosysTestsIssue00196Test, TopPor) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("por", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'por' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: por names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("GP_POR"))
      << "23.3.2: por is an instance of GP_POR";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: por has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 1u) << "23.3.2: 1 connections by name";
  {
    // .RST_DONE(reset)
    const hldb::NamedArgument *const argument = getArgument(instance, "RST_DONE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port RST_DONE";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .RST_DONE is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("reset")) << "23.3.2: the port RST_DONE connects reset";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: reset is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("reset")) << "23.3.2: reset is bound to its declaration";
  }
}

// 9.2.2, 9.4.2: top.v lines 20-24, 32-43 and 46-56 -- the three always procedures, with their statements
// ('@(posedge divcnt ...)' is legal: an edge of a vector is detected on its LSB, 9.4.2).
TEST_F(YosysTestsIssue00196Test, TopProcedures) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) if (divcnt == 0) divcnt <= DIVIDER; else divcnt <= (divcnt - 1);",
      "always @(posedge divcnt or negedge reset) if (!reset) state <= 0; else case (state) 0: state <= 1; 1"
      ": state <= 2; 2: state <= 3; 3: state <= 4; 4: state <= 5; 5: state <= 0; endcase",
      "always @* begin phases <= 6'b000000; case (state) 0: phases <= 6'b100100; 1: phases <= 6'b000110; 2:"
      " phases <= 6'b010010; 3: phases <= 6'b011000; 4: phases <= 6'b001001; 5: phases <= 6'b100001; endcas"
      "e end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of top, each with its statements";
}

// 10.3.2, 11.4.12: top.v lines 59-60, 'assign {p1i, p1l, p2i, p2l, p3i, p3l} = phases;' and
// 'assign {p1h, p2h, p3h} = ~{p1i, p2i, p3i};'
TEST_F(YosysTestsIssue00196Test, TopContinuousAssignments) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: top has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "{p1h,p2h,p3h} = ~{p1i,p2i,p3i}",
      "{p1i,p1l,p2i,p2l,p3i,p3l} = phases",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of top, each 'target = value'";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
