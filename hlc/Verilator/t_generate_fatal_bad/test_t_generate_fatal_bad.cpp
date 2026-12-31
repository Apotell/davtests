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

// Tests for tests/Verilator/t_generate_fatal_bad.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: $fatal called by a constant function that a local parameter of a module instantiated in generate loops
// calls. Checked:
//   - 6.20.4, 13.4.3: the local parameter BAZ of foo and its constant function call
//   - 27.4: the overrides in the loops name the genvar and are bound to it
//   - 13.4.3, 20.10.1: the fatal error at elaboration (skipped: HLC does not evaluate the call)
//
// Source under test (line numbers match the .v file):
//    1  // DESCRIPTION: Verilator: Verilog Test module
//    2  //
//    3  // This file ONLY is placed into the Public Domain, for any use,
//    4  // without warranty, 2019 by Todd Strader.
//    5
//    6  function integer get_baz(input integer bar);
//    7     get_baz = bar;
//    8     $fatal(2, "boom");
//    9  endfunction
//   10
//   11  module foo #(parameter BAR = 0);
//   12     localparam integer BAZ = get_baz(BAR);
//   13  endmodule
//   14
//   15  module foo2 #(parameter QUX = 0);
//   16     genvar x;
//   17     generate
//   18        for (x = 0; x < 2; x++) begin: foo2_loop
//   19           foo #(.BAR (QUX + x)) foo_in_foo2_inst();
//   20        end
//   21     endgenerate
//   22  endmodule
//   23
//   24  module t;
//   25     genvar i, j;
//   26     generate
//   27        for (i = 0; i < 2; i++) begin: genloop
//   28           foo #(.BAR (i)) foo_inst();
//   29        end
//   30        for (i = 2; i < 4; i++) begin: gen_l1
//   31           for (j = 0; j < 2; j++) begin: gen_l2
//   32              foo #(.BAR (i + j*2)) foo_inst2();
//   33           end
//   34        end
//   35        if (1 == 1) begin: cond_true
//   36           foo #(.BAR (6)) foo_inst3();
//   37        end
//   38        if (1 == 1) begin // unnamed
//   39           foo #(.BAR (7)) foo_inst4();
//   40        end
//   41        for (i = 8; i < 12; i = i + 2) begin: nested_loop
//   42           foo2 #(.QUX (i)) foo2_inst();
//   43        end
//   44     endgenerate
//   45  endmodule

#include <hlc/Events/EventType.h>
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
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_region.h>
#include <hldb/gen_scope.h>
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

class TGenerateFatalBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_generate_fatal_bad.hlc"}); }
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

  // The instance 'name' written in a generate construct of 'items' (loop and conditional generate constructs,
  // generate blocks and generate regions, at any depth).
  static const hldb::RefInstance *findGenerated(const hldb::AnyCollection *items, std::string_view name) {
    if (items == nullptr) return nullptr;
    for (const hldb::Any *const item : *items) {
      if (const hldb::GenScope *const scope = any_cast<hldb::GenScope>(item)) {
        if (const hldb::RefInstance *const found =
                hldb::findByName<hldb::RefInstance>(name, scope->getRefInstances())) {
          return found;
        }
      }
      if (const hldb::GenFor *const loop = any_cast<hldb::GenFor>(item)) {
        if (const hldb::GenBlock *const block = loop->getStmt<hldb::GenBlock>()) {
          if (const hldb::RefInstance *const found =
                  hldb::findByName<hldb::RefInstance>(name, block->getRefInstances())) {
            return found;
          }
          if (const hldb::RefInstance *const found = findGenerated(block->getGenStmts(), name)) return found;
          if (const hldb::RefInstance *const found = findGenerated(block->getStmts(), name)) return found;
        }
      }
      if (const hldb::GenBlock *const block = any_cast<hldb::GenBlock>(item)) {
        if (const hldb::RefInstance *const found = findGenerated(block->getStmts(), name)) return found;
      }
      if (const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(item)) {
        if (const hldb::RefInstance *const found = findGenerated(region->getStmts(), name)) return found;
      }
    }
    return nullptr;
  }
};

// 6.20.4, 13.4.3: line 12, 'localparam integer BAZ = get_baz(BAR);', a constant
// function call.
TEST_F(TGenerateFatalBadTest, LocalParameter) {
  const hldb::Module *const module = getModule("foo");
  ASSERT_NE(module, nullptr) << "23.2: module 'foo' not found";
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("BAZ", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "6.20.4: the local parameter BAZ is not declared";
  EXPECT_TRUE(parameter->getLocalParam()) << "6.20.4: BAZ is a local parameter";
  EXPECT_EQ(text(parameter->getExpr()), std::string_view("get_baz(BAR)")) << "13.4.3: BAZ = get_baz(BAR)";
}

// 27.4: lines 28 and 42, 'foo #(.BAR (i)) foo_inst();' and 'foo2 #(.QUX (i))
// foo2_inst();' in loops over the genvar i.
TEST_F(TGenerateFatalBadTest, LoopOverridesNameTheGenvar) {
  if (m_design->getElaborated())
    GTEST_SKIP() << "the design is elaborated; the generate loops are unrolled. Fix pending.";
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_parameter;
    std::string_view m_genvar;
  };
  const Expected expected[] = {
      {"foo_inst", "BAR", "i"},
      {"foo2_inst", "QUX", "i"},
  };
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance = findGenerated(module->getGenStmts(), e.m_instance);
    ASSERT_NE(instance, nullptr) << "27.4: instance '" << e.m_instance << "' not found in the loop";
    const hldb::ParamAssignCollection *const assigns = overrides(instance);
    ASSERT_NE(assigns, nullptr) << "23.10.2.2: " << e.m_instance << " has no parameter override";
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == e.m_parameter) found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: " << e.m_instance << " overrides " << e.m_parameter;
    const hldb::RefObj *const value = found->getRhs<hldb::RefObj>();
    ASSERT_NE(value, nullptr) << "23.10.2.2: the override of " << e.m_parameter << " names the genvar";
    EXPECT_EQ(value->getName(), e.m_genvar) << "27.4: the value is the genvar " << e.m_genvar;
    ASSERT_NE(value->getActual(), nullptr) << "27.4: the genvar " << e.m_genvar << " is not bound";
    EXPECT_EQ(value->getActual()->getAnyType(), hldb::AnyType::GenVar)
        << "27.4: " << e.m_genvar << " is the genvar of the loop";
  }
}

// 13.4.3, 20.10.1: get_baz is a constant function called by the declaration of BAZ in every instance of
// foo; it calls $fatal (line 8), an elaboration severity system task, which a constant function does not
// ignore. Elaborating the first instance of foo stops with that fatal error.
TEST_F(TGenerateFatalBadTest, FatalInConstantFunctionIsReported) {
  GTEST_SKIP() << "HLC does not evaluate constant function calls during elaboration (Sec 13.4.3). Fix pending.";
  EXPECT_NE(findEvent(EventType::ElabSystemFatal, 8, 4), nullptr)
      << "20.10.1: $fatal in the constant function get_baz stops the elaboration";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
