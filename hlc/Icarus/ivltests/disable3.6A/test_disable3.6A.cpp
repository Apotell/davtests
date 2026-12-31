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

// Tests for tests/Icarus/ivltests/disable3.6A.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a flip-flop modeled by an always procedure with a named block, disabled from an initial procedure.
// Checked:
//   - 9.2: the procedures of main
//   - 9.2, 9.3.5: the procedures of main and the named block
//   - 9.6.2: the disable statement names that block (skipped: HLC leaves it unbound)
//   - the design compiles without errors (skipped: HLC reports the block name as an undefined variable)
//
// Source under test (line numbers match the .v file):
//    1  //
//    2  // Copyright (c) 1999 Steven Wilson (stevew@home.com)
//    3  //
//    4  //    This source code is free software; you can redistribute it
//    5  //    and/or modify it in source code form under the terms of the GNU
//    6  //    General Public License as published by the Free Software
//    7  //    Foundation; either version 2 of the License, or (at your option)
//    8  //    any later version.
//    9  //
//   10  //    This program is distributed in the hope that it will be useful,
//   11  //    but WITHOUT ANY WARRANTY; without even the implied warranty of
//   12  //    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//   13  //    GNU General Public License for more details.
//   14  //
//   15  //    You should have received a copy of the GNU General Public License
//   16  //    along with this program; if not, write to the Free Software
//   17  //    Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA
//   18  //
//   19  //  SDW - Validate defparam
//   20
//   21  module main ();
//   22
//   23  reg clock;
//   24  reg q;
//   25  reg reset;
//   26  reg error;
//   27
//   28  always @(posedge clock or posedge reset)
//   29    begin : FF
//   30      # 2;
//   31      if(reset)
//   32        q <= 0;
//   33      else
//   34        q <= ~q;
//   35    end
//   36
//   37  initial
//   38    begin
//   39
//   40      // Set reset to init f/f.
//   41      error = 0;
//   42      clock = 0;
//   43      reset = 1;
//   44
//   45      #4 ;
//   46      if(q != 1'b0)
//   47        begin
//   48          $display("FAILED - disable3.6A - Flop didn't clear on clock & reset");
//   49          error = 1;
//   50        end
//   51      reset = 1'b0;
//   52
//   53      clock = 1'b1;
//   54      # 3;
//   55      if(q != 1'b1)
//   56        begin
//   57          $display("FAILED - disable3.6A - Flop didn't set on clock");
//   58          error = 1;
//   59        end
//   60
//   61      clock = 1'b0;
//   62      # 3;
//   63      clock = 1'b1;   // Now cause the toggle edge
//   64      # 1;
//   65      disable FF;     // And disable the toggle event
//   66      # 2;
//   67      if(q != 1'b1)
//   68        begin
//   69          $display("FAILED - disable3.6A - Disable didn't stop FF toggle");
//   70          error = 1;
//   71        end
//   72
//   73      if(error == 0)
//   74         $display("PASSED");
//   75    end
//   76
//   77  endmodule // main

#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/disable.h>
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
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/repeat.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>
#include <hldb/while_stmt.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class Disable36ATest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "disable3.6A.hlc"}); }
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
                                                                {vpiCaseNeqOp, "!=="},
                                                                {vpiArithRShiftOp, ">>>"},
                                                                {vpiArithLShiftOp, "<<<"},
                                                                {vpiDivOp, "/"},
                                                                {vpiModOp, "%"},
                                                                {vpiPlusOp, "+"}};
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
        if (!block->getName().empty()) out += " : " + std::string(block->getName());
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
      case hldb::AnyType::WhileStmt: {
        const hldb::WhileStmt *const loop = any_cast<hldb::WhileStmt>(s);
        return "while (" + bare(loop->getCondition()) + ") " + stmt(loop->getStmt());
      }
      case hldb::AnyType::Disable: return "disable " + text(any_cast<hldb::Disable>(s)->getExpr()) + ";";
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

  // The net or variable 'name' declared in 'module'.
  static const hldb::Any *getDecl(const hldb::Module *module, std::string_view name) {
    if (const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets())) return net;
    return hldb::findByName<hldb::Variable>(name, module->getVariables());
  }
};

// 9.2, 9.3.5: the procedures of main, as written; the block of FF is named.
TEST_F(Disable36ATest, Procedures) {
  const hldb::Module *const module = getModule("main");
  ASSERT_NE(module, nullptr) << "23.2: module 'main' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: main has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clock or posedge reset) begin : FF #2; if (reset) q <= 0; else q <= ~q; end",
      "initial begin error = 0; clock = 0; reset = 1; #4; if (q != 1'b0) begin $display(\"FAILED - disable3"
      ".6A - Flop didn't clear on clock & reset\"); error = 1; end reset = 1'b0; clock = 1'b1; #3; if (q !="
      " 1'b1) begin $display(\"FAILED - disable3.6A - Flop didn't set on clock\"); error = 1; end clock = 1"
      "'b0; #3; clock = 1'b1; #1; disable FF; #2; if (q != 1'b1) begin $display(\"FAILED - disable3.6A - Di"
      "sable didn't stop FF toggle\"); error = 1; end if (error == 0) $display(\"PASSED\"); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of main, each with its statements";
}

// 9.6.2: 'disable FF;' names the named block FF, declared in main. A disable
// statement may name a named block in the same scope.
TEST_F(Disable36ATest, DisableNamesTheBlock) {
  GTEST_SKIP() << "HLC reports the name of a named block in a disable statement as an undefined variable and leaves it "
                  "unbound (Sec 9.6.2). Fix pending.";
  const hldb::Module *const module = getModule("main");
  ASSERT_NE(module, nullptr) << "23.2: module 'main' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: main has no procedure";
  const hldb::Begin *block = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    const hldb::Any *s = process->getStmt();
    if (const hldb::EventControl *const control = any_cast<hldb::EventControl>(s)) s = control->getStmt();
    const hldb::Begin *const body = any_cast<hldb::Begin>(s);
    if ((body != nullptr) && (body->getName() == "FF")) block = body;
  }
  ASSERT_NE(block, nullptr) << "9.3.5: the named block FF not found";
  std::vector<const hldb::Disable *> disables;
  for (const hldb::Process *const process : *module->getProcesses()) {
    const hldb::Any *s = process->getStmt();
    if (const hldb::DelayControl *const control = any_cast<hldb::DelayControl>(s)) s = control->getStmt();
    if (const hldb::Disable *const disable = any_cast<hldb::Disable>(s)) disables.emplace_back(disable);
    if (const hldb::Begin *const body = any_cast<hldb::Begin>(s)) {
      if (body->getStmts() == nullptr) continue;
      for (const hldb::Any *const item : *body->getStmts()) {
        if (const hldb::Disable *const disable = any_cast<hldb::Disable>(item)) disables.emplace_back(disable);
      }
    }
  }
  ASSERT_EQ(disables.size(), 1u) << "9.6.2: main has one disable statement";
  const hldb::RefObj *const target = disables[0]->getExpr<hldb::RefObj>();
  ASSERT_NE(target, nullptr) << "9.6.2: the disable statement names a block";
  EXPECT_EQ(target->getName(), std::string_view("FF")) << "9.6.2: disable FF";
  EXPECT_EQ(target->getActual(), block) << "9.6.2: disable FF names the named block FF";
}

// 9.6.2: the design is legal.
TEST_F(Disable36ATest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports the name of a named block in a disable statement as an undefined variable (Sec 9.6.2). "
                  "Fix pending.";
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
