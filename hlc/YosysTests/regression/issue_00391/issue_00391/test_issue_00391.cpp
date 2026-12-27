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

// Tests for tests/YosysTests/regression/issue_00391
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a decoder driven from a variable array, and its testbench.
// Source under test: tests/YosysTests/regression/common.v (59 lines),
// tests/YosysTests/regression/issue_00391/top_clean.v (99 lines),
// tests/YosysTests/regression/issue_00391/testbench.v (20 lines); the lines checked are quoted with each test.
// (The original flow reads top.v for a formal check, discards it with 'design -reset', then synthesizes
// top_clean.v and simulates the result with testbench.v and common.v; common.v, top_clean.v and testbench.v
// are compiled here. top_clean.v is top.v with its '$anyseq' assignment and its assertion commented out.)
// Checked:
//   - 23.2.2.2, 6.7, 6.8: the ports, nets and variables of decode1_1 and top
//   - 10.3.2: the continuous assignments of decode1_1
//   - 9.2.2, 12.4: the always procedure of decode1_1, with its statements
//   - 10.3.1: the net declaration assignments of top
//   - 7.4: the variable array test_counts
//   - 9.2.1, 9.2.2: the procedures of top, with their statements
//   - 23.3.2.1: decoder connects decode1_1 by position, with an element of test_counts
//   - 6.7: the declaration of testbench; uut connects top by position; its initial procedure
//   - the design compiles without errors
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure

#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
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

class YosysTestsIssue00391Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00391.hlc"}); }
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

// 23.2.2.2: top_clean.v lines 1-8, 'module decode1_1(input clk, input rst, input [31:0] in_count, input in_valid,
// output in_ready, input out_ready, output out_valid);'
TEST_F(YosysTestsIssue00391Test, Decode11Ports) {
  const hldb::Module *const module = getModule("decode1_1");
  ASSERT_NE(module, nullptr) << "module 'decode1_1' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},       {"rst", vpiInput},       {"in_count", vpiInput},   {"in_valid", vpiInput},
      {"in_ready", vpiOutput}, {"out_ready", vpiInput}, {"out_valid", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 7u) << "23.2.2: 7 ports";
  for (size_t i = 0; i < 7u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: top_clean.v lines 1-12 -- the ports are nets, r_remaining_count, r_valid, r_ready
// variables.
TEST_F(YosysTestsIssue00391Test, Decode11Declarations) {
  const hldb::Module *const module = getModule("decode1_1");
  ASSERT_NE(module, nullptr) << "module 'decode1_1' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clk is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: rst is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: rst is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "6.5: rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in_count", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in_count' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: in_count is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 32u) << "6.9.1: in_count is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in_count", module->getVariables()), nullptr)
        << "6.5: in_count is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in_valid' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: in_valid is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: in_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in_valid", module->getVariables()), nullptr)
        << "6.5: in_valid is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in_ready' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: in_ready is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: in_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in_ready", module->getVariables()), nullptr)
        << "6.5: in_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out_ready' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out_ready is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: out_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out_ready", module->getVariables()), nullptr)
        << "6.5: out_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out_valid' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out_valid is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: out_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out_valid", module->getVariables()), nullptr)
        << "6.5: out_valid is a net, not a variable";
  }
  {
    const hldb::Variable *const variable =
        hldb::findByName<hldb::Variable>("r_remaining_count", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_remaining_count' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: r_remaining_count is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_remaining_count", module->getNets()), nullptr)
        << "6.5: r_remaining_count is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_valid", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_valid' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: r_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_valid", module->getNets()), nullptr)
        << "6.5: r_valid is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("r_ready", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'r_ready' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: r_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("r_ready", module->getNets()), nullptr)
        << "6.5: r_ready is a variable, not a net";
  }
}

// 10.3.2: top_clean.v lines 14-15, 'assign out_valid = r_valid;', 'assign in_ready = r_ready;'
TEST_F(YosysTestsIssue00391Test, Decode11ContinuousAssignments) {
  const hldb::Module *const module = getModule("decode1_1");
  ASSERT_NE(module, nullptr) << "23.2: module 'decode1_1' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: decode1_1 has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "in_ready = r_ready",
      "out_valid = r_valid",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of decode1_1, each 'target = value'";
}

// 9.2.2, 12.4: top_clean.v lines 17-41 -- the always procedure of decode1_1, with its statements.
TEST_F(YosysTestsIssue00391Test, Decode11Procedure) {
  const hldb::Module *const module = getModule("decode1_1");
  ASSERT_NE(module, nullptr) << "23.2: module 'decode1_1' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: decode1_1 has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin if (rst) begin r_remaining_count <= 0; r_valid <= 0; r_ready <= 0; end e"
      "lse begin if (r_remaining_count == 0) begin if (r_ready && in_valid) begin r_remaining_count <= in_c"
      "ount; r_valid <= (in_count != 0); r_ready <= 0; end else begin r_ready <= 1; r_valid <= 0; end end e"
      "lse begin r_valid <= !(((r_remaining_count == 1) && out_ready) && out_valid); r_ready <= 0; if (out_"
      "valid && out_ready) begin r_remaining_count <= (r_remaining_count - 1); end end end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of decode1_1, each with its statements";
}

// 23.2.2.2: top_clean.v line 45, 'module top(input clk);'
TEST_F(YosysTestsIssue00391Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 1u) << "23.2.2: 1 ports";
  for (size_t i = 0; i < 1u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: top_clean.v lines 46-59 -- the wires are nets, cycles, test_index, out_data_index
// variables.
TEST_F(YosysTestsIssue00391Test, TopDeclarations) {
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out_valid' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out_valid is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: out_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out_valid", module->getVariables()), nullptr)
        << "6.5: out_valid is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out_data' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out_data is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 32u) << "6.9.1: out_data is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out_data", module->getVariables()), nullptr)
        << "6.5: out_data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out_ready' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out_ready is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: out_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out_ready", module->getVariables()), nullptr)
        << "6.5: out_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rst", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rst' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: rst is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: rst is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rst", module->getVariables()), nullptr)
        << "6.5: rst is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in_ready", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in_ready' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: in_ready is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: in_ready is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in_ready", module->getVariables()), nullptr)
        << "6.5: in_ready is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("in_valid", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'in_valid' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: in_valid is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: in_valid is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in_valid", module->getVariables()), nullptr)
        << "6.5: in_valid is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("cycles", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'cycles' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: cycles is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("cycles", module->getNets()), nullptr)
        << "6.5: cycles is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("test_index", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'test_index' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: test_index is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("test_index", module->getNets()), nullptr)
        << "6.5: test_index is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("out_data_index", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'out_data_index' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 10u) << "6.9.1: out_data_index is 10 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("out_data_index", module->getNets()), nullptr)
        << "6.5: out_data_index is a variable, not a net";
  }
}

// 10.3.1: top_clean.v lines 48, 51 and 57, 'wire out_ready = 1'b1;', 'wire rst = (cycles < 3);' and
// 'wire in_valid = (test_index < 1) && (cycles > 2);' -- net declaration assignments
TEST_F(YosysTestsIssue00391Test, TopNetDeclarationAssignments) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  struct Expected {
    std::string_view m_net;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"out_ready", "1'b1"},
      {"rst", "(cycles < 3)"},
      {"in_valid", "((test_index < 1) && (cycles > 2))"},
  };
  for (const Expected &e : expected) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(e.m_net, module->getNets());
    ASSERT_NE(net, nullptr) << "6.7: net '" << e.m_net << "' not found";
    EXPECT_TRUE(net->getNetDeclAssign()) << "10.3.1: " << e.m_net << " is assigned by its declaration";
    EXPECT_EQ(text(net->getValue()), e.m_value) << "10.3.1: the value assigned to " << e.m_net;
  }
}

// 7.4: top_clean.v line 55, 'reg [31:0] test_counts [0:1];' -- an unpacked array of two 32-bit
// variables.
TEST_F(YosysTestsIssue00391Test, TopTestCounts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::Variable *const array = hldb::findByName<hldb::Variable>("test_counts", module->getVariables());
  ASSERT_NE(array, nullptr) << "7.4: the array test_counts is not declared";
  const hldb::ArrayTypespec *const type = hldb::getTypespec<hldb::ArrayTypespec>(array);
  ASSERT_NE(type, nullptr) << "7.4: test_counts is an unpacked array";
  ASSERT_NE(type->getRange(), nullptr) << "7.4: test_counts has no unpacked dimension";
  EXPECT_EQ(text(type->getRange()->getLeftExpr()), std::string_view("0")) << "7.4: the dimension [0:1]";
  EXPECT_EQ(text(type->getRange()->getRightExpr()), std::string_view("1")) << "7.4: the dimension [0:1]";
  const hldb::Typespec *const element = hldb::getTypespec(type->getElemTypespec());
  ASSERT_NE(element, nullptr) << "7.4: test_counts has no element type";
  EXPECT_EQ(hldb::getBitWidth(element).value_or(0), 32u) << "7.4: each element of test_counts is 32 bits wide";
}

// 9.2.1, 9.2.2: top_clean.v lines 61-77 and 87-98 -- the procedures of top, with their statements.
TEST_F(YosysTestsIssue00391Test, TopProcedures) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin cycles <= (cycles + 1); end",
      "always @(posedge clk) begin if (cycles < 1) begin end end",
      "initial begin cycles = 0; test_index = 0; end",
      "always @(posedge clk) begin if (!rst) begin if (in_valid && in_ready) begin test_index <= (test_inde"
      "x + 1); end if (out_ready && out_valid) begin out_data_index <= (out_data_index + 1); end end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of top, each with its statements";
}

// 23.3.2.1: top_clean.v lines 79-85, 'decode1_1 decoder(clk, rst, test_counts[test_index], in_valid, in_ready,
// out_ready, out_valid);'
TEST_F(YosysTestsIssue00391Test, TopDecoder) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("decoder", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'decoder' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: decoder names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("decode1_1"))
      << "23.3.2: decoder is an instance of decode1_1";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'decoder' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module decode1_1 is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("decode1_1")) << "23.3.2: decoder is bound to decode1_1";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: decoder has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 7u) << "23.3.2: 7 connections by position";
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
    // rst (to rst)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 1 has no port";
    EXPECT_EQ(low->getName(), std::string_view("rst")) << "23.3.2.1: position 1 is the port rst";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("rst")) << "23.3.2: the port rst connects rst";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: rst is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("rst")) << "23.3.2: rst is bound to its declaration";
  }
  {
    // test_counts[test_index] (to in_count)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 2 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 2 has no port";
    EXPECT_EQ(low->getName(), std::string_view("in_count")) << "23.3.2.1: position 2 is the port in_count";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("test_counts[test_index]"))
        << "23.3.2: the port in_count connects test_counts[test_index]";
  }
  {
    // in_valid (to in_valid)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(3);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 3 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 3 has no port";
    EXPECT_EQ(low->getName(), std::string_view("in_valid")) << "23.3.2.1: position 3 is the port in_valid";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("in_valid"))
        << "23.3.2: the port in_valid connects in_valid";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: in_valid is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("in_valid")) << "23.3.2: in_valid is bound to its declaration";
  }
  {
    // in_ready (to in_ready)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(4);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 4 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 4 has no port";
    EXPECT_EQ(low->getName(), std::string_view("in_ready")) << "23.3.2.1: position 4 is the port in_ready";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("in_ready"))
        << "23.3.2: the port in_ready connects in_ready";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: in_ready is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("in_ready")) << "23.3.2: in_ready is bound to its declaration";
  }
  {
    // out_ready (to out_ready)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(5);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 5 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 5 has no port";
    EXPECT_EQ(low->getName(), std::string_view("out_ready")) << "23.3.2.1: position 5 is the port out_ready";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("out_ready"))
        << "23.3.2: the port out_ready connects out_ready";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: out_ready is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("out_ready")) << "23.3.2: out_ready is bound to its declaration";
  }
  {
    // out_valid (to out_valid)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(6);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 6 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 6 has no port";
    EXPECT_EQ(low->getName(), std::string_view("out_valid")) << "23.3.2.1: position 6 is the port out_valid";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("out_valid"))
        << "23.3.2: the port out_valid connects out_valid";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: out_valid is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("out_valid")) << "23.3.2: out_valid is bound to its declaration";
  }
}

// 6.7, 6.8: testbench.v line 2, 'reg clk;' -- the declarations of testbench.
TEST_F(YosysTestsIssue00391Test, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
}

// 23.3.2: testbench.v line 17, 'top uut (clk);'
TEST_F(YosysTestsIssue00391Test, TestbenchUut) {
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
  ASSERT_EQ(instance->getArguments()->size(), 1u) << "23.3.2: 1 connections by position";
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
}

// 9.2.1, 9.2.2: testbench.v lines 4-15 -- the procedures of testbench, with their statements.
TEST_F(YosysTestsIssue00391Test, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin #0 clk = 0; repeat (10000) begin #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// The design is legal: common.v, top_clean.v and testbench.v compile without errors.
TEST_F(YosysTestsIssue00391Test, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0) << "the design is legal";
  EXPECT_EQ(stats.m_syntaxes, 0) << "the design is legal";
  EXPECT_EQ(stats.m_errors, 0) << "the design is legal";
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsIssue00391Test, CheckerModules) {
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
