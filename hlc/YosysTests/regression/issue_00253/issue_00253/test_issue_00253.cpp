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

// Tests for tests/YosysTests/regression/issue_00253
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: an always procedure that assigns to an output net, and its testbench.
// Source under test: tests/YosysTests/regression/common.v (59 lines),
// tests/YosysTests/regression/issue_00253/top.v (232 lines),
// tests/YosysTests/regression/issue_00253/testbench.v (54 lines); the lines checked are quoted with each test.
// (The original flow synthesizes top.v with Yosys and simulates the result with testbench.v and common.v; the
// three files are compiled here, so the testbench has the modules it instantiates.)
// (HLC also reports each of these assignments as a model property with an invalid value (the reference to the
// net out as the target of a procedural assignment); those reports follow from the errors above and are not
// checked separately.)
// Checked:
//   - 23.2.2.2, 6.7: the ports of top and the variable state
//   - 9.2.2, 12.5: the always procedure of top, with its statements
//   - 6.5, 10.4.2: the 54 procedural assignments to the net out are reported (IllegalWireLhs)
//   - 6.7, 6.8: the declarations and initializers of testbench
//   - 23.3.2.1: uut connects top by position
//   - 9.2.1, 9.2.2: the procedures of testbench, with their statements
//   - 27.4: the loop generate construct of testbench and the check_X instance it holds
//   - 23.2.2.2, 9.2.2: the ports and the always procedure of check_X
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure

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
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/for_stmt.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_region.h>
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

class YosysTestsIssue00253Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00253.hlc"}); }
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

// 23.2.2.2: top.v line 1, 'module top(input clk,input[3:0] in, output [7:0] out);'
TEST_F(YosysTestsIssue00253Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
      {"in", vpiInput},
      {"out", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.2: top.v lines 1-2 -- the ports are nets, 'reg[2:0] state;' a variable.
TEST_F(YosysTestsIssue00253Test, TopDeclarations) {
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
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: in is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("in", module->getVariables()), nullptr)
        << "6.5: in is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: out is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "6.5: out is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("state", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'state' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 3u) << "6.9.1: state is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("state", module->getNets()), nullptr)
        << "6.5: state is a variable, not a net";
  }
}

// 9.2.2, 12.5: top.v lines 3-231 -- one always procedure: 'out<=0;' then a case on state whose
// items test in with if statements.
TEST_F(YosysTestsIssue00253Test, TopProcedure) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin out <= 0; case (state) 0: begin if (in == 0) begin state <= 1; out <= 0;"
      " end if (in == 1) begin state <= 2; out <= 1; end if (in == 2) begin state <= 5; out <= 2; end end 1"
      ": begin if (in == 0) begin state <= 1; out <= 3; end if (in == 1) begin state <= 3; out <= 4; end if"
      " (in == 2) begin state <= 1; out <= 5; end if (in == 3) begin state <= 3; out <= 6; end if (in == 4)"
      " begin state <= 2; out <= 7; end if (in == 5) begin state <= 5; out <= 8; end if (in == 6) begin sta"
      "te <= 3; out <= 9; end if (in == 7) begin state <= 5; out <= 10; end if (in == 8) begin state <= 3; "
      "out <= 11; end if (in == 9) begin state <= 2; out <= 12; end end 2: begin if (in == 0) begin state <"
      "= 2; out <= 13; end if (in == 1) begin state <= 2; out <= 14; end if (in == 2) begin state <= 1; out"
      " <= 15; end if (in == 3) begin state <= 1; out <= 16; end if (in == 4) begin state <= 2; out <= 17; "
      "end if (in == 5) begin state <= 2; out <= 18; end if (in == 6) begin state <= 2; out <= 19; end if ("
      "in == 7) begin state <= 5; out <= 20; end if (in == 8) begin state <= 5; out <= 21; end if (in == 9)"
      " begin state <= 2; out <= 22; end end 3: begin if (in == 0) begin state <= 3; out <= 23; end if (in "
      "== 1) begin state <= 3; out <= 24; end if (in == 2) begin state <= 3; out <= 25; end if (in == 3) be"
      "gin state <= 3; out <= 26; end if (in == 4) begin state <= 4; out <= 27; end if (in == 5) begin stat"
      "e <= 5; out <= 28; end if (in == 6) begin state <= 3; out <= 29; end if (in == 7) begin state <= 5; "
      "out <= 30; end if (in == 8) begin state <= 3; out <= 31; end if (in == 9) begin state <= 2; out <= 3"
      "2; end end 4: begin if (in == 0) begin state <= 4; out <= 33; end if (in == 1) begin state <= 4; out"
      " <= 34; end if (in == 2) begin state <= 3; out <= 35; end if (in == 3) begin state <= 3; out <= 36; "
      "end if (in == 4) begin state <= 4; out <= 37; end if (in == 5) begin state <= 2; out <= 38; end if ("
      "in == 6) begin state <= 2; out <= 39; end if (in == 7) begin state <= 5; out <= 40; end if (in == 8)"
      " begin state <= 5; out <= 41; end if (in == 9) begin state <= 2; out <= 42; end end 5: begin if (in "
      "== 0) begin state <= 1; out <= 43; end if (in == 1) begin state <= 1; out <= 44; end if (in == 2) be"
      "gin state <= 1; out <= 45; end if (in == 3) begin state <= 1; out <= 46; end if (in == 4) begin stat"
      "e <= 2; out <= 47; end if (in == 5) begin state <= 5; out <= 48; end if (in == 6) begin state <= 5; "
      "out <= 49; end if (in == 7) begin state <= 5; out <= 50; end if (in == 8) begin state <= 5; out <= 5"
      "1; end if (in == 9) begin state <= 2; out <= 52; end end endcase end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of top, each with its statements";
}

// 10.4.2, 6.5: top.v lines 4-229 -- out is an output declared without a data type, a net; the 54
// nonblocking assignments 'out<=...' in the always procedure assign to a net, which only a variable may
// be.
TEST_F(YosysTestsIssue00253Test, ReportsIllegalWireLhs) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"out", 4, 17},   {"out", 9, 41},   {"out", 13, 41},  {"out", 17, 41},  {"out", 23, 41},  {"out", 27, 41},
      {"out", 31, 41},  {"out", 35, 41},  {"out", 39, 41},  {"out", 43, 41},  {"out", 47, 41},  {"out", 51, 41},
      {"out", 55, 41},  {"out", 59, 41},  {"out", 65, 41},  {"out", 69, 41},  {"out", 73, 41},  {"out", 77, 41},
      {"out", 81, 41},  {"out", 85, 41},  {"out", 89, 41},  {"out", 93, 41},  {"out", 97, 41},  {"out", 101, 41},
      {"out", 107, 41}, {"out", 111, 41}, {"out", 115, 41}, {"out", 119, 41}, {"out", 123, 41}, {"out", 127, 41},
      {"out", 131, 41}, {"out", 135, 41}, {"out", 139, 41}, {"out", 143, 41}, {"out", 149, 41}, {"out", 153, 41},
      {"out", 157, 41}, {"out", 161, 41}, {"out", 165, 41}, {"out", 169, 41}, {"out", 173, 41}, {"out", 177, 41},
      {"out", 181, 41}, {"out", 185, 41}, {"out", 191, 41}, {"out", 195, 41}, {"out", 199, 41}, {"out", 203, 41},
      {"out", 207, 41}, {"out", 211, 41}, {"out", 215, 41}, {"out", 219, 41}, {"out", 223, 41}, {"out", 227, 41},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::IllegalWireLhs, e.m_name, e.m_line, e.m_column), nullptr)
        << "6.5: 'out<=' at line " << e.m_line << " assigns to the net out in a procedure";
  }
}

// 6.7, 6.8: testbench.v lines 4 and 19-22, 'reg clk;', 'reg [3:0] in = 2;', 'reg [1:0] count = 0;', 'reg init = 0;',
// 'wire [7:0] out;' -- the declarations of testbench.
TEST_F(YosysTestsIssue00253Test, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("out", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'out' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: out is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: out is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("out", module->getVariables()), nullptr)
        << "6.5: out is a net, not a variable";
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
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: in is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("in", module->getNets()), nullptr) << "6.5: in is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("count", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'count' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 2u) << "6.9.1: count is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("count", module->getNets()), nullptr)
        << "6.5: count is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("init", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'init' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: init is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("init", module->getNets()), nullptr) << "6.5: init is a variable, not a net";
  }
}

// 6.8: testbench.v lines 19-21 -- the variables declared with an initial value.
TEST_F(YosysTestsIssue00253Test, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("in", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'in' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: in has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("2")) << "6.8: in is initialized to 2";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("count", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'count' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: count has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: count is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("init", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'init' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: init has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: init is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2: testbench.v line 32, 'top uut(clk,in,out);'
TEST_F(YosysTestsIssue00253Test, TestbenchUut) {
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
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2: 3 connections by position";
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
    // in (to in)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 1 has no port";
    EXPECT_EQ(low->getName(), std::string_view("in")) << "23.3.2.1: position 1 is the port in";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("in")) << "23.3.2: the port in connects in";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: in is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("in")) << "23.3.2: in is bound to its declaration";
  }
  {
    // out (to out)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 2 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 2 has no port";
    EXPECT_EQ(low->getName(), std::string_view("out")) << "23.3.2.1: position 2 is the port out";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("out")) << "23.3.2: the port out connects out";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: out is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("out")) << "23.3.2: out is bound to its declaration";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 6-17 and 24-30 -- the procedures of testbench, with their statements.
TEST_F(YosysTestsIssue00253Test, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin #0 clk = 0; repeat (10000) begin #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
      "always @(posedge clk) begin in = (in + 7); count = (count + 1); if (count == 2'b11) init = 1; end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// 27.4, 23.3.2.1: testbench.v lines 34-40, 'for (index=0; index <= 7; index=index+1) begin: gen_code_label check_X
// check_output(clk,init,out[index]); end'
TEST_F(YosysTestsIssue00253Test, TestbenchGenerate) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getGenStmts(), nullptr) << "27.3: testbench has no generate region";
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: testbench has one generate region";
  const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(module->getGenStmts()->at(0));
  ASSERT_NE(region, nullptr) << "27.3: 'generate ... endgenerate' is a generate region";
  ASSERT_NE(region->getStmts(), nullptr) << "27.3: the generate region is empty";
  ASSERT_EQ(region->getStmts()->size(), 1u) << "27.3: the region holds one loop generate construct";
  const hldb::GenFor *const loop = any_cast<hldb::GenFor>(region->getStmts()->at(0));
  ASSERT_NE(loop, nullptr) << "27.4: 'for (index=0; index <= 7; index=index+1)' is a loop generate construct";
  EXPECT_EQ(text(loop->getCondition()), std::string_view("(index <= 7)")) << "27.4: the loop condition";
  const hldb::GenBlock *const block = loop->getStmt<hldb::GenBlock>();
  ASSERT_NE(block, nullptr) << "27.4: the body of the loop is a generate block";
  EXPECT_EQ(block->getName(), std::string_view("gen_code_label")) << "27.4: 'begin: gen_code_label'";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("check_output", block->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'check_output' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: check_output names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("check_X"))
      << "23.3.2: check_output is an instance of check_X";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'check_output' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module check_X is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("check_X")) << "23.3.2: check_output is bound to check_X";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: check_output has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2: 3 connections by position";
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
    // init (to init)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 1 has no port";
    EXPECT_EQ(low->getName(), std::string_view("init")) << "23.3.2.1: position 1 is the port init";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("init")) << "23.3.2: the port init connects init";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: init is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("init")) << "23.3.2: init is bound to its declaration";
  }
  {
    // out[index] (to A)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 2 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 2 has no port";
    EXPECT_EQ(low->getName(), std::string_view("A")) << "23.3.2.1: position 2 is the port A";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("out[index]"))
        << "23.3.2: the port A connects out[index]";
  }
}

// 23.2.2.2: testbench.v line 44, 'module check_X(input clk,input init, input A);'
TEST_F(YosysTestsIssue00253Test, CheckXPorts) {
  const hldb::Module *const module = getModule("check_X");
  ASSERT_NE(module, nullptr) << "module 'check_X' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
      {"init", vpiInput},
      {"A", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 9.2.2, 11.4.6: testbench.v lines 45-53 -- the always procedure of check_X, with its
// case equality to 1'bX.
TEST_F(YosysTestsIssue00253Test, CheckXProcedure) {
  const hldb::Module *const module = getModule("check_X");
  ASSERT_NE(module, nullptr) << "23.2: module 'check_X' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: check_X has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin #1; if ((A === 1'bX) && (init == 1'b1)) begin $display(\"ERROR: ASSERTIO"
      "N FAILED in %m:\", $time, \" \", A); $stop; end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of check_X, each with its statements";
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsIssue00253Test, CheckerModules) {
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
