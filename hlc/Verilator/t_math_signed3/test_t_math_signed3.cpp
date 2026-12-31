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

// Tests for tests/Verilator/t_math_signed3.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: signed and unsigned operands of comparisons, $signed and assignments.
// Checked:
//   - 6.8: the signedness and width of the declarations of t
//   - 10.3.1, 11.7: the net declaration assignments
//   - 23.2.2.2, 10.3.2: the ports and assignment of sub
//   - 23.3.2.2: the instance of sub
//   - the design compiles without errors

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

class TMathSigned3Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_signed3.hlc"}); }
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

// 6.8: lines 11-40 and 44-46, the declarations of t with their signedness and width.
TEST_F(TMathSigned3Test, Declarations) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  struct Expected {
    std::string_view m_name;
    bool m_signed;
    uint64_t m_width;
  };
  const Expected expected[] = {
      {"bug729_au", false, 2u},  {"bug729_as", true, 2u},   {"bug729_b", false, 3u},   {"bug729_yuu", false, 1u},
      {"bug729_ysu", false, 1u}, {"bug729_yus", false, 1u}, {"bug729_yss", false, 1u}, {"bug729_zuu", false, 1u},
      {"bug729_zsu", false, 1u}, {"bug729_zus", false, 1u}, {"bug729_zss", false, 1u}, {"bug733_a", false, 4u},
      {"bug733_yu", false, 4u},  {"bug733_ys", true, 4u},   {"bug733_zu", false, 4u},  {"bug733_zs", true, 4u},
      {"bug733_qu", false, 4u},  {"bug733_qs", true, 4u},   {"bug349_s", true, 33u},   {"bug349_u", true, 33u},
      {"sb11", true, 2u},        {"subout_u", false, 4u},   {"cond_a", false, 6u},     {"cond_b", false, 6u},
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

// 10.3.1, 11.7: lines 11-38 and 44-46, the values of the net declaration assignments.
TEST_F(TMathSigned3Test, NetDeclarationAssignments) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"bug729_au", "~0"},
      {"bug729_as", "~0"},
      {"bug729_b", "~0"},
      {"bug729_yuu", "($signed(2'b11) == 3'b111)"},
      {"bug729_ysu", "($signed(2'sb11) == 3'b111)"},
      {"bug729_yus", "($signed(2'b11) == 3'sb111)"},
      {"bug729_yss", "($signed(2'sb11) == 3'sb111)"},
      {"bug729_zuu", "(2'sb11 == 3'b111)"},
      {"bug729_zsu", "(2'sb11 == 3'b111)"},
      {"bug729_zus", "(2'sb11 == 3'sb111)"},
      {"bug729_zss", "(2'sb11 == 3'sb111)"},
      {"bug733_a", "4'b0010"},
      {"bug733_yu", "$signed(|bug733_a)"},
      {"bug733_ys", "$signed(|bug733_a)"},
      {"bug733_zu", "$signed(2'b11)"},
      {"bug733_zs", "$signed(2'sb11)"},
      {"bug733_qu", "2'sb11"},
      {"bug733_qs", "2'sb11"},
      {"sb11", "2'sb11"},
      {"cond_a", "(1'b1 ? 3'sb111 : 5'sb11111)"},
      {"cond_b", "(1'b0 ? 3'sb111 : 5'sb11111)"},
  };
  for (const Expected &e : expected) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(e.m_name, module->getNets());
    ASSERT_NE(net, nullptr) << "6.7: the net " << e.m_name << " is not declared";
    EXPECT_TRUE(net->getNetDeclAssign()) << "10.3.1: the declaration of " << e.m_name << " assigns it";
    EXPECT_EQ(text(net->getValue()), e.m_value) << "10.3.1: " << e.m_name << " = " << e.m_value;
  }
}

// 23.2.2.2: lines 97-98, 'module sub (input [3:0] a, output [3:0] z);'.
TEST_F(TMathSigned3Test, SubPorts) {
  const hldb::Module *const module = getModule("sub");
  ASSERT_NE(module, nullptr) << "module 'sub' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"a", vpiInput},
      {"z", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: 2 ports";
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.2.2.2: lines 97-98, a and z are unsigned and 4 bits wide.
TEST_F(TMathSigned3Test, SubDeclarations) {
  const hldb::Module *const module = getModule("sub");
  ASSERT_NE(module, nullptr) << "23.2: module 'sub' not found";
  struct Expected {
    std::string_view m_name;
    bool m_signed;
    uint64_t m_width;
  };
  const Expected expected[] = {
      {"a", false, 4u},
      {"z", false, 4u},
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

// 10.3.2: line 99, 'assign z = a;'.
TEST_F(TMathSigned3Test, SubAssignment) {
  const hldb::Module *const module = getModule("sub");
  ASSERT_NE(module, nullptr) << "23.2: module 'sub' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: sub has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "z = a",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of sub, each 'target = value'";
}

// 23.3.2.2: line 41, 'sub sub (.a(2'sb11), .z(subout_u));'.
TEST_F(TMathSigned3Test, SubInstance) {
  const hldb::Module *const module = getModule("t");
  ASSERT_NE(module, nullptr) << "23.2: module 't' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("sub", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'sub' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: sub names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("sub"))
      << "23.3.2: sub is an instance of sub";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'sub' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module sub is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("sub")) << "23.3.2: sub is bound to sub";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: sub has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by name";
  {
    // .a(2'sb11)
    const hldb::NamedArgument *const argument = getArgument(instance, "a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port a";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .a is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("2'sb11")) << "23.3.2: the port a connects 2'sb11";
  }
  {
    // .z(subout_u)
    const hldb::NamedArgument *const argument = getArgument(instance, "z");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port z";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .z is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("subout_u")) << "23.3.2: the port z connects subout_u";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: subout_u is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("subout_u")) << "23.3.2: subout_u is bound to its declaration";
  }
}

// 11.7: the design is legal.
TEST_F(TMathSigned3Test, CompilesWithoutErrors) {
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
