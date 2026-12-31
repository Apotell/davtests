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

// Tests for tests/Verilator/t_math_signed6.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a signed value assigned to the signed and unsigned members of a packed structure.
// Checked:
//   - 6.8: the signedness and width of src and dst
//   - 7.2.1: the members of the packed structure
//   - 10.9.2: the assignment patterns
//   - the design compiles without errors
//
// Source under test (line numbers match the .v file):
//    1  // DESCRIPTION: Verilator: Verilog Test module
//    2  //
//    3  // This file ONLY is placed into the Public Domain, for any use,
//    4  // without warranty, 2015 by Iztok Jeras.
//    5
//    6  `define checkh(gotv,expv) do if ((gotv) !== (expv)) begin $write("%%Error: %s:%0d:  got='h%x exp='h%x\n",  ...
//    7
//    8    module t (/*AUTOARG*/);
//    9
//   10     // signed source
//   11     logic   signed  [8-1:0] src;
//   12
//   13     // destination structure
//   14     struct packed {
//   15       logic   signed [16-1:0] s;
//   16       logic unsigned [16-1:0] u;
//   17     } dst;
//   18
//   19     initial begin
//   20        // bug882
//   21        // verilator lint_off WIDTH
//   22        src = 8'sh05;
//   23        dst = '{s: src, u: src};
//   24        `checkh (dst.s, 16'h0005);
//   25        `checkh (dst.u, 16'h0005);
//   26
//   27        src = 8'shf5;
//   28        dst = '{s: src, u: src};
//   29        `checkh (dst.s, 16'hfff5);
//   30        `checkh (dst.u, 16'hfff5);
//   31        // verilator lint_on WIDTH
//   32
//   33        $write("*-* All Finished *-*\n");
//   34        $finish;
//   35     end
//   36  endmodule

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
#include <hldb/struct_typespec.h>
#include <hldb/typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>
#include <hldb/while_stmt.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class TMathSigned6Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_signed6.hlc"}); }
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

// 6.8, 7.2.1: line 11, 'logic signed [8-1:0] src;'; lines 14-17, dst is a packed structure of
// two 16-bit members, unsigned as a whole (no signed keyword after packed).
TEST_F(TMathSigned6Test, Declarations) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  struct Expected {
    std::string_view m_name;
    bool m_signed;
    uint64_t m_width;
  };
  const Expected expected[] = {
      {"src", true, 8u},
      {"dst", false, 32u},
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

// 7.2.1: lines 14-17, 'struct packed { logic signed [16-1:0] s; logic unsigned [16-1:0] u; } dst;'.
TEST_F(TMathSigned6Test, StructureMembers) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  const hldb::Variable *const dst = hldb::findByName<hldb::Variable>("dst", module->getVariables());
  ASSERT_NE(dst, nullptr) << "6.8: the variable dst is not declared";
  const hldb::StructTypespec *const type = hldb::getTypespec<hldb::StructTypespec>(dst);
  ASSERT_NE(type, nullptr) << "7.2: dst is a structure";
  ASSERT_NE(type->getStruct(), nullptr) << "7.2: the structure of dst";
  EXPECT_TRUE(type->getStruct()->getPacked()) << "7.2.1: the structure is packed";
  ASSERT_NE(type->getStruct()->getMembers(), nullptr) << "7.2: the structure has no member";
  ASSERT_EQ(type->getStruct()->getMembers()->size(), 2u) << "7.2: the structure has two members";
  struct Expected {
    std::string_view m_name;
    bool m_signed;
  };
  const Expected expected[] = {{"s", true}, {"u", false}};
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::TypespecMember *const member = type->getStruct()->getMembers()->at(i);
    EXPECT_EQ(member->getName(), expected[i].m_name) << "7.2: member " << i;
    ASSERT_NE(member->getTypespec(), nullptr) << "7.2: " << expected[i].m_name << " has no type";
    const hldb::Typespec *const memberType = member->getTypespec()->getActual();
    ASSERT_NE(memberType, nullptr) << "7.2: the type of " << expected[i].m_name << " is not bound";
    EXPECT_EQ(hldb::getSigned(memberType), expected[i].m_signed)
        << "7.2.1: " << expected[i].m_name << " is " << (expected[i].m_signed ? "signed" : "unsigned");
    EXPECT_EQ(hldb::getBitWidth(memberType).value_or(0), 16u) << "7.2.1: " << expected[i].m_name << " is 16 bits wide";
  }
}

// 10.9.2: lines 23 and 28, 'dst = '{s: src, u: src};' -- an assignment pattern naming the members, the
// second and sixth statement of the initial procedure.
TEST_F(TMathSigned6Test, AssignmentPatterns) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.1: t has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.1: t has one initial procedure";
  const hldb::Begin *const block = any_cast<hldb::Begin>(module->getProcesses()->at(0)->getStmt());
  ASSERT_NE(block, nullptr) << "9.3.1: the initial procedure is a begin-end block";
  ASSERT_NE(block->getStmts(), nullptr) << "9.3.1: the block is empty";
  ASSERT_GE(block->getStmts()->size(), 6u) << "9.3.1: the block has at least six statements";
  for (size_t i : {1u, 5u}) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(i));
    ASSERT_NE(assignment, nullptr) << "10.4: statement " << i << " is an assignment";
    EXPECT_EQ(text(assignment->getLhs()), std::string_view("dst")) << "10.4: statement " << i << " assigns dst";
    const hldb::Operation *const pattern = any_cast<hldb::Operation>(assignment->getRhs());
    ASSERT_NE(pattern, nullptr) << "10.9.2: the value is an assignment pattern";
    EXPECT_EQ(pattern->getOpType(), vpiAssignmentPatternOp) << "10.9.2: the value is an assignment pattern";
    ASSERT_NE(pattern->getOperands(), nullptr) << "10.9.2: the pattern is empty";
    EXPECT_EQ(pattern->getOperands()->size(), 2u) << "10.9.2: the pattern names the two members";
  }
}

// 10.9.2: the design is legal.
TEST_F(TMathSigned6Test, CompilesWithoutErrors) {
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
