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

// Tests for tests/Verilator/t_math_signed2.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a min/max search over a delay line of signed values.
// Checked:
//   - 23.2.2.1: the port of t
//   - 6.8: the signedness and width of the declarations
//   - 7.4: the signed unpacked array delay_minmax
//   - 10.3.2, 11.7: the continuous assignment with $signed
//   - 9.2, 22.6: the procedures, without the `ifdef TEST_VERBOSE regions
//   - the design compiles without errors
//
// Source under test (line numbers match the .v file):
//    1  // DESCRIPTION: Verilator: Verilog Test module
//    2  //
//    3  // This file ONLY is placed into the Public Domain, for any use,
//    4  // without warranty, 2007 by Peter Debacker.
//    5
//    6  module t (/*AUTOARG*/
//    7    // Inputs
//    8    clk
//    9    );
//   10    input clk;
//   11
//   12    reg        [10:0] in;
//   13    reg  signed[7:0]  min;
//   14    reg  signed[7:0]  max;
//   15    wire signed[7:0]  filtered_data;
//   16    reg  signed[7:0]  delay_minmax[31:0];
//   17    integer k;
//   18
//   19    initial begin
//   20      in = 11'b10000001000;
//   21      for(k=0;k<32;k=k+1)
//   22        delay_minmax[k] = 0;
//   23    end
//   24
//   25     assign filtered_data = $signed(in[10:3]);
//   26
//   27     always @(posedge clk) begin
//   28        in = in + 8;
//   29  `ifdef TEST_VERBOSE
//   30        $write("filtered_data: %d\n", filtered_data);
//   31  `endif
//   32        // delay line shift
//   33        for (k=31;k>0;k=k-1) begin
//   34       delay_minmax[k] = delay_minmax[k-1];
//   35        end
//   36        delay_minmax[0] = filtered_data;
//   37  `ifdef TEST_VERBOSE
//   38        $write("delay_minmax[0]  = %d\n", delay_minmax[0]);
//   39        $write("delay_minmax[31] = %d\n", delay_minmax[31]);
//   40  `endif
//   41        // find min and max
//   42        min = 127;
//   43        max = -128;
//   44  `ifdef TEST_VERBOSE
//   45        $write("max init: %d\n", max);
//   46        $write("min init: %d\n", min);
//   47  `endif
//   48        for(k=0;k<32;k=k+1) begin
//   49       if ((delay_minmax[k]) > $signed(max))
//   50         max = delay_minmax[k];
//   51       if ((delay_minmax[k]) < $signed(min))
//   52         min = delay_minmax[k];
//   53        end
//   54  `ifdef TEST_VERBOSE
//   55        $write("max: %d\n", max);
//   56        $write("min: %d\n", min);
//   57  `endif
//   58        if (min == 127) begin
//   59       $stop;
//   60        end
//   61        else if (filtered_data >= -61) begin
//   62       $write("*-* All Finished *-*\n");
//   63       $finish;
//   64        end
//   65     end
//   66  endmodule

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
#include <hldb/while_stmt.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class TMathSigned2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_signed2.hlc"}); }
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
                                                                {vpiPlusOp, "+"},
                                                                {vpiUnaryOrOp, "|"}};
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

// 23.2.2.1: lines 6-10, 'module t (clk); input clk;'.
TEST_F(TMathSigned2Test, Ports) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "module 't' not found";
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

// 6.8, 6.11: lines 12-17 -- 'reg [10:0] in;', 'reg signed [7:0] min, max;', 'wire signed [7:0]
// filtered_data;', 'integer k;' (integer is a signed 32-bit type).
TEST_F(TMathSigned2Test, Declarations) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  struct Expected {
    std::string_view m_name;
    bool m_signed;
    uint64_t m_width;
  };
  const Expected expected[] = {
      {"in", false, 11u}, {"min", true, 8u}, {"max", true, 8u}, {"filtered_data", true, 8u}, {"k", true, 32u},
  };
  for (const Expected &e : expected) {
    const hldb::Any *const decl = getDecl(module, e.m_name);
    ASSERT_NE(decl, nullptr) << "6.5, 6.8: '" << e.m_name << "' is not declared";
    const hldb::Typespec *const type = hldb::getTypespec(decl);
    ASSERT_NE(type, nullptr) << "6.8: '" << e.m_name << "' has no type";
    EXPECT_EQ(hldb::getSigned(type), e.m_signed)
        << "6.8: " << e.m_name << " is " << (e.m_signed ? "signed" : "unsigned");
    if (e.m_width == 0u) continue;
    const std::optional<uint64_t> width = hldb::getBitWidth(decl);
    ASSERT_TRUE(width.has_value()) << "6.9.1: the width of " << e.m_name;
    EXPECT_EQ(*width, e.m_width) << "6.9.1: " << e.m_name << " is " << e.m_width << " bits wide";
  }
}

// 7.4: line 16, 'reg signed [7:0] delay_minmax[31:0];'.
TEST_F(TMathSigned2Test, DelayLine) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  const hldb::Variable *const array = hldb::findByName<hldb::Variable>("delay_minmax", module->getVariables());
  ASSERT_NE(array, nullptr) << "7.4: the array delay_minmax is not declared";
  const hldb::ArrayTypespec *const type = hldb::getTypespec<hldb::ArrayTypespec>(array);
  ASSERT_NE(type, nullptr) << "7.4: delay_minmax is an unpacked array";
  ASSERT_NE(type->getRange(), nullptr) << "7.4: delay_minmax has no unpacked dimension";
  EXPECT_EQ(text(type->getRange()->getLeftExpr()), std::string_view("31")) << "7.4: the dimension [31:0]";
  EXPECT_EQ(text(type->getRange()->getRightExpr()), std::string_view("0")) << "7.4: the dimension [31:0]";
  const hldb::Typespec *const element = hldb::getTypespec(type->getElemTypespec());
  ASSERT_NE(element, nullptr) << "7.4: delay_minmax has no element type";
  EXPECT_EQ(hldb::getBitWidth(element).value_or(0), 8u) << "7.4: each element of delay_minmax is 8 bits wide";
  EXPECT_TRUE(hldb::getSigned(element)) << "7.4: the elements of delay_minmax are signed";
}

// 10.3.2, 11.7: line 25, 'assign filtered_data = $signed(in[10:3]);'.
TEST_F(TMathSigned2Test, ContinuousAssignment) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: t has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "filtered_data = $signed(in[10:3])",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of t, each 'target = value'";
}

// 9.2, 11.7, 22.6: lines 19-65 -- TEST_VERBOSE is not defined, so the $write calls of its `ifdef
// regions are not compiled.
TEST_F(TMathSigned2Test, Procedures) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: t has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin in = 11'b10000001000; for (k = 0; k < 32; k = (k + 1)) delay_minmax[k] = 0; end",
      "always @(posedge clk) begin in = (in + 8); for (k = 31; k > 0; k = (k - 1)) begin delay_minmax[k] = "
      "delay_minmax[(k - 1)]; end delay_minmax[0] = filtered_data; min = 127; max = -128; for (k = 0; k < 3"
      "2; k = (k + 1)) begin if (delay_minmax[k] > $signed(max)) max = delay_minmax[k]; if (delay_minmax[k]"
      " < $signed(min)) min = delay_minmax[k]; end if (min == 127) begin $stop; end else if (filtered_data "
      ">= -61) begin $write(\"*-* All Finished *-*\\n\"); $finish; end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of t, each with its statements";
}

// 11.7: the design is legal.
TEST_F(TMathSigned2Test, CompilesWithoutErrors) {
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
