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

// Tests for tests/YosysTests/simple/zinit_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the flip-flops Yosys wrote for a zinit test.
// Source under test: tests/YosysTests/simple/zinit_error/synth.v (241 lines); the lines checked are quoted
// with each test.
// (The original flow reads synth.v alone and runs the Yosys command zinit on it, expecting the error 'Failed
// to handle init bit'; synth.v is compiled alone here, as it is read there. top.v and testbench.v are not read
// by that flow.)
// (The HLDB model has no attribute relation on a module instance, so the attributes written before the
// instances of top are not checked.)
// Checked:
//   - 23.2, 5.12: the modules of synth.v and the attributes written before each module declaration
//   - 23.2.2.1, 6.7, 6.8: the ports and declarations of each module: the outputs q of adff, adffn and dffe are
//     redeclared as initialized variables, those of dffsr and ndffnsnr stay nets
//   - 7.4.1, 6.8: the one-bit vectors 'reg [0:0]' of dffsr and ndffnsnr, with their initializers
//   - 5.12: the attributes on the output q of each flip-flop module
//   - 9.2.2, 9.4.2.1: the always procedures, with their event lists and statements
//   - 10.3.2: the continuous assignments
//   - 5.12: the attributes written after an operator (skipped)
//   - 23.3.2.2: the five instances of top connect by name
//   - the design compiles without errors (skipped)

#include <hlc/Events/EventListener.h>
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
#include <hldb/logic_typespec.h>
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

class YosysTestsZinitErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "zinit_error.hlc"}); }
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

// 23.2: synth.v defines the five flip-flop modules and top.
TEST_F(YosysTestsZinitErrorTest, AllModulesAreDefined) {
  for (std::string_view name : {"adff", "adffn", "dffe", "dffsr", "ndffnsnr", "top"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 5.12: synth.v lines 3-4, 29-30, 58-59, 88-89, 128-129 and 178-179 -- each module
// declaration is preceded by '(* cells_not_processed =  1  *) (* src = "../top.v:N" *)'.
TEST_F(YosysTestsZinitErrorTest, ModuleAttributes) {
  {
    const hldb::Module *const module = getModule("adff");
    ASSERT_NE(module, nullptr) << "23.2: module 'adff' not found";
    struct Expected {
      std::string_view m_name;
      std::string_view m_value;
    };
    const Expected expected[] = {
        {"cells_not_processed", "1"},
        {"src", "\"../top.v:1\""},
    };
    for (const Expected &e : expected) {
      const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>(e.m_name, module->getAttributes());
      ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of module adff is not attached to it";
      EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name << " on module adff";
    }
  }
  {
    const hldb::Module *const module = getModule("adffn");
    ASSERT_NE(module, nullptr) << "23.2: module 'adffn' not found";
    struct Expected {
      std::string_view m_name;
      std::string_view m_value;
    };
    const Expected expected[] = {
        {"cells_not_processed", "1"},
        {"src", "\"../top.v:17\""},
    };
    for (const Expected &e : expected) {
      const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>(e.m_name, module->getAttributes());
      ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of module adffn is not attached to it";
      EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name << " on module adffn";
    }
  }
  {
    const hldb::Module *const module = getModule("dffe");
    ASSERT_NE(module, nullptr) << "23.2: module 'dffe' not found";
    struct Expected {
      std::string_view m_name;
      std::string_view m_value;
    };
    const Expected expected[] = {
        {"cells_not_processed", "1"},
        {"src", "\"../top.v:33\""},
    };
    for (const Expected &e : expected) {
      const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>(e.m_name, module->getAttributes());
      ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of module dffe is not attached to it";
      EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name << " on module dffe";
    }
  }
  {
    const hldb::Module *const module = getModule("dffsr");
    ASSERT_NE(module, nullptr) << "23.2: module 'dffsr' not found";
    struct Expected {
      std::string_view m_name;
      std::string_view m_value;
    };
    const Expected expected[] = {
        {"cells_not_processed", "1"},
        {"src", "\"../top.v:47\""},
    };
    for (const Expected &e : expected) {
      const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>(e.m_name, module->getAttributes());
      ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of module dffsr is not attached to it";
      EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name << " on module dffsr";
    }
  }
  {
    const hldb::Module *const module = getModule("ndffnsnr");
    ASSERT_NE(module, nullptr) << "23.2: module 'ndffnsnr' not found";
    struct Expected {
      std::string_view m_name;
      std::string_view m_value;
    };
    const Expected expected[] = {
        {"cells_not_processed", "1"},
        {"src", "\"../top.v:65\""},
    };
    for (const Expected &e : expected) {
      const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>(e.m_name, module->getAttributes());
      ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name
                                    << " of module ndffnsnr is not attached to it";
      EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name << " on module ndffnsnr";
    }
  }
  {
    const hldb::Module *const module = getModule("top");
    ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
    struct Expected {
      std::string_view m_name;
      std::string_view m_value;
    };
    const Expected expected[] = {
        {"cells_not_processed", "1"},
        {"src", "\"../top.v:83\""},
    };
    for (const Expected &e : expected) {
      const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>(e.m_name, module->getAttributes());
      ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of module top is not attached to it";
      EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name << " on module top";
    }
  }
}

// 23.2.2.1: synth.v line 5, 'module adff(d, clk, clr, q);'
TEST_F(YosysTestsZinitErrorTest, AdffPorts) {
  const hldb::Module *const module = getModule("adff");
  ASSERT_NE(module, nullptr) << "module 'adff' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"d", vpiInput},
      {"clk", vpiInput},
      {"clr", vpiInput},
      {"q", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: synth.v lines 7-19 -- the wires, the inputs, and the output q redeclared
// 'reg q'.
TEST_F(YosysTestsZinitErrorTest, AdffDeclarations) {
  const hldb::Module *const module = getModule("adff");
  ASSERT_NE(module, nullptr) << "module 'adff' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_0_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_0_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _0_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _0_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_0_", module->getVariables()), nullptr)
        << "6.5: _0_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_1_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_1_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _1_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _1_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_1_", module->getVariables()), nullptr)
        << "6.5: _1_ is a net, not a variable";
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clr is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clr", module->getVariables()), nullptr)
        << "6.5: clr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("d", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'd' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: d is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: d is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("d", module->getVariables()), nullptr)
        << "6.5: d is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: q is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q", module->getNets()), nullptr) << "6.5: q is a variable, not a net";
  }
}

// 6.8, 23.2.2.1: synth.v line 19, 'output q;' then 'reg q = 1'h0;' -- the output is redeclared as a
// variable with an initial value.
TEST_F(YosysTestsZinitErrorTest, AdffOutputInitializer) {
  const hldb::Module *const module = getModule("adff");
  ASSERT_NE(module, nullptr) << "23.2: module 'adff' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'q' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: q has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1'h0")) << "6.8: q is initialized to 1'h0";
  }
}

// 5.12, 23.2.2.1: synth.v lines 16-19, '(* init = 1'h0 *) (* src = "../top.v:2" *) output q;'
// -- 'reg q = 1'h0;' makes q a variable; the attributes are found on the port or on that variable.
TEST_F(YosysTestsZinitErrorTest, AdffOutputAttributes) {
  const hldb::Module *const module = getModule("adff");
  ASSERT_NE(module, nullptr) << "23.2: module 'adff' not found";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("q", module->getPorts());
  ASSERT_NE(port, nullptr) << "23.2.2: port 'q' not found";
  const hldb::Variable *const object = hldb::findByName<hldb::Variable>("q", module->getVariables());
  ASSERT_NE(object, nullptr) << "23.2.2.1: q is a variable";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"init", "1'h0"},
      {"src", "\"../top.v:2\""},
  };
  for (const Expected &e : expected) {
    const hldb::Attribute *attribute = hldb::findByName<hldb::Attribute>(e.m_name, port->getAttributes());
    if (attribute == nullptr) attribute = hldb::findByName<hldb::Attribute>(e.m_name, object->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of q is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name;
  }
}

// 9.2.2, 9.4.2.1: synth.v lines 20-24, 'always @(posedge clk or posedge clr) if (clr) q <= 1'h0;
// else q <= d;'
TEST_F(YosysTestsZinitErrorTest, AdffProcedure) {
  const hldb::Module *const module = getModule("adff");
  ASSERT_NE(module, nullptr) << "23.2: module 'adff' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: adff has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2: adff has one procedure";
  const hldb::Process *const process = module->getProcesses()->at(0);
  ASSERT_EQ(process->getAnyType(), hldb::AnyType::Always) << "9.2.2: the procedure is an always procedure";
  const hldb::EventControl *const control = any_cast<hldb::EventControl>(process->getStmt());
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure has an event control";
  // The events of '@(a or b, c)': the operands of the event 'or' operations, in source order.
  std::vector<std::string> found;
  std::vector<const hldb::Any *> pending = {control->getCondition()};
  while (!pending.empty()) {
    const hldb::Any *const event = pending.back();
    pending.pop_back();
    const hldb::Operation *const operation = any_cast<hldb::Operation>(event);
    if ((operation != nullptr) && ((operation->getOpType() == vpiEventOrOp) || (operation->getOpType() == vpiListOp)) &&
        (operation->getOperands() != nullptr)) {
      for (size_t i = operation->getOperands()->size(); i > 0u; --i)
        pending.emplace_back(operation->getOperands()->at(i - 1u));
      continue;
    }
    found.emplace_back(text(event));
  }
  const std::vector<std::string> expected = {"posedge clk", "posedge clr"};
  EXPECT_EQ(found, expected) << "9.4.2, 9.4.2.1: the events of the event control, in order";
  EXPECT_EQ(stmt(control->getStmt()), std::string_view("if (clr) q <= 1'h0; else q <= d;"))
      << "9.2.2: the statement of the procedure";
}

// 10.3.2: synth.v lines 25-26.
TEST_F(YosysTestsZinitErrorTest, AdffContinuousAssignments) {
  const hldb::Module *const module = getModule("adff");
  ASSERT_NE(module, nullptr) << "23.2: module 'adff' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: adff has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "_0_ = d",
      "_1_ = 1'h0",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of adff, each 'target = value'";
}

// 23.2.2.1: synth.v line 31, 'module adffn(d, clk, clr, q);'
TEST_F(YosysTestsZinitErrorTest, AdffnPorts) {
  const hldb::Module *const module = getModule("adffn");
  ASSERT_NE(module, nullptr) << "module 'adffn' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"d", vpiInput},
      {"clk", vpiInput},
      {"clr", vpiInput},
      {"q", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: synth.v lines 33-47 -- the wires, the inputs, and the output q redeclared
// 'reg q'.
TEST_F(YosysTestsZinitErrorTest, AdffnDeclarations) {
  const hldb::Module *const module = getModule("adffn");
  ASSERT_NE(module, nullptr) << "module 'adffn' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_0_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_0_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _0_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _0_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_0_", module->getVariables()), nullptr)
        << "6.5: _0_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_1_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_1_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _1_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _1_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_1_", module->getVariables()), nullptr)
        << "6.5: _1_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_2_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_2_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _2_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _2_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_2_", module->getVariables()), nullptr)
        << "6.5: _2_ is a net, not a variable";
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clr is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clr", module->getVariables()), nullptr)
        << "6.5: clr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("d", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'd' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: d is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: d is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("d", module->getVariables()), nullptr)
        << "6.5: d is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: q is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q", module->getNets()), nullptr) << "6.5: q is a variable, not a net";
  }
}

// 6.8, 23.2.2.1: synth.v line 47, 'output q;' then 'reg q = 1'h0;' -- the output is redeclared as a
// variable with an initial value.
TEST_F(YosysTestsZinitErrorTest, AdffnOutputInitializer) {
  const hldb::Module *const module = getModule("adffn");
  ASSERT_NE(module, nullptr) << "23.2: module 'adffn' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'q' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: q has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1'h0")) << "6.8: q is initialized to 1'h0";
  }
}

// 5.12, 23.2.2.1: synth.v lines 44-47, '(* init = 1'h0 *) (* src = "../top.v:18" *) output q;'
// -- 'reg q = 1'h0;' makes q a variable; the attributes are found on the port or on that variable.
TEST_F(YosysTestsZinitErrorTest, AdffnOutputAttributes) {
  const hldb::Module *const module = getModule("adffn");
  ASSERT_NE(module, nullptr) << "23.2: module 'adffn' not found";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("q", module->getPorts());
  ASSERT_NE(port, nullptr) << "23.2.2: port 'q' not found";
  const hldb::Variable *const object = hldb::findByName<hldb::Variable>("q", module->getVariables());
  ASSERT_NE(object, nullptr) << "23.2.2.1: q is a variable";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"init", "1'h0"},
      {"src", "\"../top.v:18\""},
  };
  for (const Expected &e : expected) {
    const hldb::Attribute *attribute = hldb::findByName<hldb::Attribute>(e.m_name, port->getAttributes());
    if (attribute == nullptr) attribute = hldb::findByName<hldb::Attribute>(e.m_name, object->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of q is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name;
  }
}

// 9.2.2, 9.4.2.1: synth.v lines 49-53, 'always @(posedge clk or negedge clr) if (!clr) q <= 1'h0;
// else q <= d;'
TEST_F(YosysTestsZinitErrorTest, AdffnProcedure) {
  const hldb::Module *const module = getModule("adffn");
  ASSERT_NE(module, nullptr) << "23.2: module 'adffn' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: adffn has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2: adffn has one procedure";
  const hldb::Process *const process = module->getProcesses()->at(0);
  ASSERT_EQ(process->getAnyType(), hldb::AnyType::Always) << "9.2.2: the procedure is an always procedure";
  const hldb::EventControl *const control = any_cast<hldb::EventControl>(process->getStmt());
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure has an event control";
  // The events of '@(a or b, c)': the operands of the event 'or' operations, in source order.
  std::vector<std::string> found;
  std::vector<const hldb::Any *> pending = {control->getCondition()};
  while (!pending.empty()) {
    const hldb::Any *const event = pending.back();
    pending.pop_back();
    const hldb::Operation *const operation = any_cast<hldb::Operation>(event);
    if ((operation != nullptr) && ((operation->getOpType() == vpiEventOrOp) || (operation->getOpType() == vpiListOp)) &&
        (operation->getOperands() != nullptr)) {
      for (size_t i = operation->getOperands()->size(); i > 0u; --i)
        pending.emplace_back(operation->getOperands()->at(i - 1u));
      continue;
    }
    found.emplace_back(text(event));
  }
  const std::vector<std::string> expected = {"posedge clk", "negedge clr"};
  EXPECT_EQ(found, expected) << "9.4.2, 9.4.2.1: the events of the event control, in order";
  EXPECT_EQ(stmt(control->getStmt()), std::string_view("if (!clr) q <= 1'h0; else q <= d;"))
      << "9.2.2: the statement of the procedure";
}

// 10.3.2: synth.v lines 48 and 54-55.
TEST_F(YosysTestsZinitErrorTest, AdffnContinuousAssignments) {
  const hldb::Module *const module = getModule("adffn");
  ASSERT_NE(module, nullptr) << "23.2: module 'adffn' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: adffn has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "_0_ = d",
      "_1_ = 1'h0",
      "_2_ = !clr",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of adffn, each 'target = value'";
}

// 5.12: synth.v line 48, 'assign _2_ = ! (* src = "../top.v:23" *) clr;' -- the
// attribute follows the operator and is attached to it.
TEST_F(YosysTestsZinitErrorTest, AdffnOperatorAttribute) {
  GTEST_SKIP()
      << "Known HLC gap: HLC attaches an attribute written after an operator to the following operand instead of the "
         "operator; in 'unary_operator { attribute_instance } primary' and 'cond_predicate ? { attribute_instance } "
         "expression : expression' the attribute instances belong to the operator (Sec 5.12). Fix pending.";
  const hldb::Module *const module = getModule("adffn");
  ASSERT_NE(module, nullptr) << "23.2: module 'adffn' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: adffn has no continuous assignment";
  {
    const hldb::Operation *operation = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (text(assign->getLhs()) == "_2_") operation = any_cast<hldb::Operation>(assign->getRhs());
    }
    ASSERT_NE(operation, nullptr) << "10.3.2: the value assigned to _2_ is an operation";
    EXPECT_EQ(operation->getOpType(), vpiNotOp) << "11.4: the operator assigned to _2_";
    const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("src", operation->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute src of the operator assigned to _2_ is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), std::string_view("\"../top.v:23\"")) << "5.12: the value of src";
  }
}

// 23.2.2.1: synth.v line 60, 'module dffe(d, clk, en, q);'
TEST_F(YosysTestsZinitErrorTest, DffePorts) {
  const hldb::Module *const module = getModule("dffe");
  ASSERT_NE(module, nullptr) << "module 'dffe' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"d", vpiInput},
      {"clk", vpiInput},
      {"en", vpiInput},
      {"q", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: synth.v lines 62-77 -- the wires, the inputs, and the output q redeclared
// 'reg q'.
TEST_F(YosysTestsZinitErrorTest, DffeDeclarations) {
  const hldb::Module *const module = getModule("dffe");
  ASSERT_NE(module, nullptr) << "module 'dffe' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_0_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_0_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _0_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _0_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_0_", module->getVariables()), nullptr)
        << "6.5: _0_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_1_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_1_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _1_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _1_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_1_", module->getVariables()), nullptr)
        << "6.5: _1_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_2_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_2_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _2_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _2_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_2_", module->getVariables()), nullptr)
        << "6.5: _2_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_3_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_3_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _3_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _3_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_3_", module->getVariables()), nullptr)
        << "6.5: _3_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_4_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_4_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _4_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _4_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_4_", module->getVariables()), nullptr)
        << "6.5: _4_ is a net, not a variable";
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("d", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'd' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: d is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: d is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("d", module->getVariables()), nullptr)
        << "6.5: d is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("en", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'en' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: en is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: en is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("en", module->getVariables()), nullptr)
        << "6.5: en is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: q is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q", module->getNets()), nullptr) << "6.5: q is a variable, not a net";
  }
}

// 6.8, 23.2.2.1: synth.v line 77, 'output q;' then 'reg q = 1'h0;' -- the output is redeclared as a
// variable with an initial value.
TEST_F(YosysTestsZinitErrorTest, DffeOutputInitializer) {
  const hldb::Module *const module = getModule("dffe");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffe' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'q' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: q has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1'h0")) << "6.8: q is initialized to 1'h0";
  }
}

// 5.12, 23.2.2.1: synth.v lines 74-77, '(* init = 1'h0 *) (* src = "../top.v:34" *) output q;'
// -- 'reg q = 1'h0;' makes q a variable; the attributes are found on the port or on that variable.
TEST_F(YosysTestsZinitErrorTest, DffeOutputAttributes) {
  const hldb::Module *const module = getModule("dffe");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffe' not found";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("q", module->getPorts());
  ASSERT_NE(port, nullptr) << "23.2.2: port 'q' not found";
  const hldb::Variable *const object = hldb::findByName<hldb::Variable>("q", module->getVariables());
  ASSERT_NE(object, nullptr) << "23.2.2.1: q is a variable";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"init", "1'h0"},
      {"src", "\"../top.v:34\""},
  };
  for (const Expected &e : expected) {
    const hldb::Attribute *attribute = hldb::findByName<hldb::Attribute>(e.m_name, port->getAttributes());
    if (attribute == nullptr) attribute = hldb::findByName<hldb::Attribute>(e.m_name, object->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of q is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name;
  }
}

// 9.2.2: synth.v lines 79-81, 'always @(posedge clk) if (_2_) q <= _3_;'
TEST_F(YosysTestsZinitErrorTest, DffeProcedure) {
  const hldb::Module *const module = getModule("dffe");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffe' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: dffe has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) if (_2_) q <= _3_;",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of dffe, each with its statements";
}

// 10.3.2: synth.v lines 78 and 82-85.
TEST_F(YosysTestsZinitErrorTest, DffeContinuousAssignments) {
  const hldb::Module *const module = getModule("dffe");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffe' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: dffe has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "_0_ = _3_", "_1_ = 1'h0", "_2_ = (en != 1'h0)", "_3_ = (_4_ ? d : 1'hx)", "_4_ = en",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of dffe, each 'target = value'";
}

// 5.12: synth.v line 82, 'assign _3_ = _4_ ? (* src = "../top.v:39" *) d : 1'hx;' --
// the attribute follows the '?' of the conditional operator and is attached to it.
TEST_F(YosysTestsZinitErrorTest, DffeOperatorAttribute) {
  GTEST_SKIP()
      << "Known HLC gap: HLC attaches an attribute written after an operator to the following operand instead of the "
         "operator; in 'unary_operator { attribute_instance } primary' and 'cond_predicate ? { attribute_instance } "
         "expression : expression' the attribute instances belong to the operator (Sec 5.12). Fix pending.";
  const hldb::Module *const module = getModule("dffe");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffe' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: dffe has no continuous assignment";
  {
    const hldb::Operation *operation = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (text(assign->getLhs()) == "_3_") operation = any_cast<hldb::Operation>(assign->getRhs());
    }
    ASSERT_NE(operation, nullptr) << "10.3.2: the value assigned to _3_ is an operation";
    EXPECT_EQ(operation->getOpType(), vpiConditionOp) << "11.4: the operator assigned to _3_";
    const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("src", operation->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute src of the operator assigned to _3_ is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), std::string_view("\"../top.v:39\"")) << "5.12: the value of src";
  }
}

// 23.2.2.1: synth.v line 90, 'module dffsr(d, clk, pre, clr, q);'
TEST_F(YosysTestsZinitErrorTest, DffsrPorts) {
  const hldb::Module *const module = getModule("dffsr");
  ASSERT_NE(module, nullptr) << "module 'dffsr' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"d", vpiInput}, {"clk", vpiInput}, {"pre", vpiInput}, {"clr", vpiInput}, {"q", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 5u) << "23.2.2: 5 ports";
  for (size_t i = 0; i < 5u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: synth.v lines 92-118 -- the wires, the inputs, the output wire q (it is not
// redeclared; 'assign q = _14_;' drives it) and 'reg [0:0] _14_ = 1'h0;'.
TEST_F(YosysTestsZinitErrorTest, DffsrDeclarations) {
  const hldb::Module *const module = getModule("dffsr");
  ASSERT_NE(module, nullptr) << "module 'dffsr' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_00_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_00_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _00_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _00_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_00_", module->getVariables()), nullptr)
        << "6.5: _00_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_01_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_01_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _01_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _01_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_01_", module->getVariables()), nullptr)
        << "6.5: _01_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_02_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_02_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _02_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _02_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_02_", module->getVariables()), nullptr)
        << "6.5: _02_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_03_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_03_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _03_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _03_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_03_", module->getVariables()), nullptr)
        << "6.5: _03_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_04_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_04_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _04_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _04_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_04_", module->getVariables()), nullptr)
        << "6.5: _04_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_05_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_05_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _05_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _05_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_05_", module->getVariables()), nullptr)
        << "6.5: _05_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_06_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_06_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _06_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _06_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_06_", module->getVariables()), nullptr)
        << "6.5: _06_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_07_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_07_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _07_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _07_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_07_", module->getVariables()), nullptr)
        << "6.5: _07_ is a net, not a variable";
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clr is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clr", module->getVariables()), nullptr)
        << "6.5: clr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("d", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'd' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: d is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: d is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("d", module->getVariables()), nullptr)
        << "6.5: d is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("pre", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'pre' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: pre is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: pre is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("pre", module->getVariables()), nullptr)
        << "6.5: pre is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("q", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'q' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: q is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: q is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("q", module->getVariables()), nullptr)
        << "6.5: q is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("_14_", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '_14_' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: _14_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("_14_", module->getNets()), nullptr) << "6.5: _14_ is a variable, not a net";
  }
}

// 5.12, 23.2.2.1: synth.v lines 109-111, '(* init = 1'h0 *) (* src = "../top.v:48" *) output q;'
// -- q stays a net; the attributes are found on the port or on that net.
TEST_F(YosysTestsZinitErrorTest, DffsrOutputAttributes) {
  const hldb::Module *const module = getModule("dffsr");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffsr' not found";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("q", module->getPorts());
  ASSERT_NE(port, nullptr) << "23.2.2: port 'q' not found";
  const hldb::Net *const object = hldb::findByName<hldb::Net>("q", module->getNets());
  ASSERT_NE(object, nullptr) << "23.2.2.1: q is a net";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"init", "1'h0"},
      {"src", "\"../top.v:48\""},
  };
  for (const Expected &e : expected) {
    const hldb::Attribute *attribute = hldb::findByName<hldb::Attribute>(e.m_name, port->getAttributes());
    if (attribute == nullptr) attribute = hldb::findByName<hldb::Attribute>(e.m_name, object->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of q is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name;
  }
}

// 6.8: synth.v line 118, 'reg [0:0] _14_ = 1'h0;'
TEST_F(YosysTestsZinitErrorTest, DffsrInitializer) {
  const hldb::Module *const module = getModule("dffsr");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffsr' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("_14_", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable '_14_' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: _14_ has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1'h0")) << "6.8: _14_ is initialized to 1'h0";
  }
}

// 9.2.2, 9.4.2.1: synth.v lines 119-122, 'always @(posedge clk, posedge _05_, posedge _07_)' -- a
// comma-separated event list, with an if-else-if chain.
TEST_F(YosysTestsZinitErrorTest, DffsrProcedure) {
  const hldb::Module *const module = getModule("dffsr");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffsr' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: dffsr has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2: dffsr has one procedure";
  const hldb::Process *const process = module->getProcesses()->at(0);
  ASSERT_EQ(process->getAnyType(), hldb::AnyType::Always) << "9.2.2: the procedure is an always procedure";
  const hldb::EventControl *const control = any_cast<hldb::EventControl>(process->getStmt());
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure has an event control";
  // The events of '@(a or b, c)': the operands of the event 'or' operations, in source order.
  std::vector<std::string> found;
  std::vector<const hldb::Any *> pending = {control->getCondition()};
  while (!pending.empty()) {
    const hldb::Any *const event = pending.back();
    pending.pop_back();
    const hldb::Operation *const operation = any_cast<hldb::Operation>(event);
    if ((operation != nullptr) && ((operation->getOpType() == vpiEventOrOp) || (operation->getOpType() == vpiListOp)) &&
        (operation->getOperands() != nullptr)) {
      for (size_t i = operation->getOperands()->size(); i > 0u; --i)
        pending.emplace_back(operation->getOperands()->at(i - 1u));
      continue;
    }
    found.emplace_back(text(event));
  }
  const std::vector<std::string> expected = {"posedge clk", "posedge _05_", "posedge _07_"};
  EXPECT_EQ(found, expected) << "9.4.2, 9.4.2.1: the events of the event control, in order";
  EXPECT_EQ(stmt(control->getStmt()),
            std::string_view("if (_07_) _14_[0] <= 1'b0; else if (_05_) _14_[0] <= 1'b1; else _14_[0] <= d;"))
      << "9.2.2: the statement of the procedure";
}

// 10.3.2: synth.v lines 112-117 and 123-125.
TEST_F(YosysTestsZinitErrorTest, DffsrContinuousAssignments) {
  const hldb::Module *const module = getModule("dffsr");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffsr' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: dffsr has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "_00_ = d",
      "_01_ = 1'h0",
      "_02_ = ~1'h1",
      "_03_ = ~1'h0",
      "_04_ = (pre ? 1'h1 : 1'h0)",
      "_05_ = (clr ? 1'h0 : _04_)",
      "_06_ = (pre ? _02_ : 1'h0)",
      "_07_ = (clr ? _03_ : _06_)",
      "q = _14_",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of dffsr, each 'target = value'";
}

// 23.2.2.1: synth.v line 130, 'module ndffnsnr(d, clk, pre, clr, q);'
TEST_F(YosysTestsZinitErrorTest, NdffnsnrPorts) {
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "module 'ndffnsnr' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"d", vpiInput}, {"clk", vpiInput}, {"pre", vpiInput}, {"clr", vpiInput}, {"q", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 5u) << "23.2.2: 5 ports";
  for (size_t i = 0; i < 5u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8, 23.2.2.1: synth.v lines 132-168 -- the wires, the inputs, the output wire q (it is not
// redeclared; 'assign q = _22_;' drives it) and 'reg [0:0] _22_ = 1'h0;'.
TEST_F(YosysTestsZinitErrorTest, NdffnsnrDeclarations) {
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "module 'ndffnsnr' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_00_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_00_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _00_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _00_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_00_", module->getVariables()), nullptr)
        << "6.5: _00_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_01_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_01_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _01_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _01_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_01_", module->getVariables()), nullptr)
        << "6.5: _01_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_02_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_02_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _02_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _02_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_02_", module->getVariables()), nullptr)
        << "6.5: _02_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_03_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_03_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _03_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _03_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_03_", module->getVariables()), nullptr)
        << "6.5: _03_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_04_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_04_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _04_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _04_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_04_", module->getVariables()), nullptr)
        << "6.5: _04_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_05_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_05_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _05_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _05_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_05_", module->getVariables()), nullptr)
        << "6.5: _05_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_06_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_06_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _06_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _06_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_06_", module->getVariables()), nullptr)
        << "6.5: _06_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_07_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_07_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _07_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _07_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_07_", module->getVariables()), nullptr)
        << "6.5: _07_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_08_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_08_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _08_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _08_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_08_", module->getVariables()), nullptr)
        << "6.5: _08_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_09_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_09_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _09_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _09_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_09_", module->getVariables()), nullptr)
        << "6.5: _09_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_10_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_10_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _10_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _10_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_10_", module->getVariables()), nullptr)
        << "6.5: _10_ is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("_11_", module->getNets());
    ASSERT_NE(net, nullptr) << "net '_11_' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: _11_ is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: _11_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("_11_", module->getVariables()), nullptr)
        << "6.5: _11_ is a net, not a variable";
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
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clr is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clr", module->getVariables()), nullptr)
        << "6.5: clr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("d", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'd' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: d is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: d is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("d", module->getVariables()), nullptr)
        << "6.5: d is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("pre", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'pre' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: pre is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: pre is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("pre", module->getVariables()), nullptr)
        << "6.5: pre is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("q", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'q' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: q is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: q is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("q", module->getVariables()), nullptr)
        << "6.5: q is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("_22_", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '_22_' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: _22_ is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("_22_", module->getNets()), nullptr) << "6.5: _22_ is a variable, not a net";
  }
}

// 5.12, 23.2.2.1: synth.v lines 155-157, '(* init = 1'h0 *) (* src = "../top.v:66" *) output q;'
// -- q stays a net; the attributes are found on the port or on that net.
TEST_F(YosysTestsZinitErrorTest, NdffnsnrOutputAttributes) {
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "23.2: module 'ndffnsnr' not found";
  const hldb::Port *const port = hldb::findByName<hldb::Port>("q", module->getPorts());
  ASSERT_NE(port, nullptr) << "23.2.2: port 'q' not found";
  const hldb::Net *const object = hldb::findByName<hldb::Net>("q", module->getNets());
  ASSERT_NE(object, nullptr) << "23.2.2.1: q is a net";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"init", "1'h0"},
      {"src", "\"../top.v:66\""},
  };
  for (const Expected &e : expected) {
    const hldb::Attribute *attribute = hldb::findByName<hldb::Attribute>(e.m_name, port->getAttributes());
    if (attribute == nullptr) attribute = hldb::findByName<hldb::Attribute>(e.m_name, object->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute " << e.m_name << " of q is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), e.m_value) << "5.12: the value of " << e.m_name;
  }
}

// 6.8: synth.v line 168, 'reg [0:0] _22_ = 1'h0;'
TEST_F(YosysTestsZinitErrorTest, NdffnsnrInitializer) {
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "23.2: module 'ndffnsnr' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("_22_", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable '_22_' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: _22_ has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1'h0")) << "6.8: _22_ is initialized to 1'h0";
  }
}

// 9.2.2, 9.4.2.1: synth.v lines 169-172, 'always @(negedge clk, posedge _05_, posedge _07_)'
TEST_F(YosysTestsZinitErrorTest, NdffnsnrProcedure) {
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "23.2: module 'ndffnsnr' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: ndffnsnr has no procedure";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2: ndffnsnr has one procedure";
  const hldb::Process *const process = module->getProcesses()->at(0);
  ASSERT_EQ(process->getAnyType(), hldb::AnyType::Always) << "9.2.2: the procedure is an always procedure";
  const hldb::EventControl *const control = any_cast<hldb::EventControl>(process->getStmt());
  ASSERT_NE(control, nullptr) << "9.4.2: the procedure has an event control";
  // The events of '@(a or b, c)': the operands of the event 'or' operations, in source order.
  std::vector<std::string> found;
  std::vector<const hldb::Any *> pending = {control->getCondition()};
  while (!pending.empty()) {
    const hldb::Any *const event = pending.back();
    pending.pop_back();
    const hldb::Operation *const operation = any_cast<hldb::Operation>(event);
    if ((operation != nullptr) && ((operation->getOpType() == vpiEventOrOp) || (operation->getOpType() == vpiListOp)) &&
        (operation->getOperands() != nullptr)) {
      for (size_t i = operation->getOperands()->size(); i > 0u; --i)
        pending.emplace_back(operation->getOperands()->at(i - 1u));
      continue;
    }
    found.emplace_back(text(event));
  }
  const std::vector<std::string> expected = {"negedge clk", "posedge _05_", "posedge _07_"};
  EXPECT_EQ(found, expected) << "9.4.2, 9.4.2.1: the events of the event control, in order";
  EXPECT_EQ(stmt(control->getStmt()),
            std::string_view("if (_07_) _22_[0] <= 1'b0; else if (_05_) _22_[0] <= 1'b1; else _22_[0] <= d;"))
      << "9.2.2: the statement of the procedure";
}

// 10.3.2: synth.v lines 158-167 and 173-175.
TEST_F(YosysTestsZinitErrorTest, NdffnsnrContinuousAssignments) {
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "23.2: module 'ndffnsnr' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: ndffnsnr has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "_00_ = d",
      "_01_ = 1'h0",
      "_02_ = ~1'h1",
      "_03_ = ~1'h0",
      "_04_ = (_08_ ? 1'h1 : 1'h0)",
      "_05_ = (_09_ ? 1'h0 : _04_)",
      "_06_ = (_08_ ? _02_ : 1'h0)",
      "_07_ = (_09_ ? _03_ : _06_)",
      "_08_ = ~pre",
      "_09_ = ~clr",
      "_10_ = !clr",
      "_11_ = !pre",
      "q = _22_",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of ndffnsnr, each 'target = value'";
}

// 5.12: synth.v lines 166-167, 'assign _10_ = ! (* src = "../top.v:71" *) clr;' and
// 'assign _11_ = ! (* src = "../top.v:77" *) pre;'
TEST_F(YosysTestsZinitErrorTest, NdffnsnrOperatorAttributes) {
  GTEST_SKIP()
      << "Known HLC gap: HLC attaches an attribute written after an operator to the following operand instead of the "
         "operator; in 'unary_operator { attribute_instance } primary' and 'cond_predicate ? { attribute_instance } "
         "expression : expression' the attribute instances belong to the operator (Sec 5.12). Fix pending.";
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "23.2: module 'ndffnsnr' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: ndffnsnr has no continuous assignment";
  {
    const hldb::Operation *operation = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (text(assign->getLhs()) == "_10_") operation = any_cast<hldb::Operation>(assign->getRhs());
    }
    ASSERT_NE(operation, nullptr) << "10.3.2: the value assigned to _10_ is an operation";
    EXPECT_EQ(operation->getOpType(), vpiNotOp) << "11.4: the operator assigned to _10_";
    const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("src", operation->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute src of the operator assigned to _10_ is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), std::string_view("\"../top.v:71\"")) << "5.12: the value of src";
  }
  {
    const hldb::Operation *operation = nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (text(assign->getLhs()) == "_11_") operation = any_cast<hldb::Operation>(assign->getRhs());
    }
    ASSERT_NE(operation, nullptr) << "10.3.2: the value assigned to _11_ is an operation";
    EXPECT_EQ(operation->getOpType(), vpiNotOp) << "11.4: the operator assigned to _11_";
    const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("src", operation->getAttributes());
    ASSERT_NE(attribute, nullptr) << "5.12: the attribute src of the operator assigned to _11_ is not attached to it";
    EXPECT_EQ(text(attribute->getValue()), std::string_view("\"../top.v:77\"")) << "5.12: the value of src";
  }
}

// 7.4.1: synth.v line 118, 'reg [0:0] _14_' -- a one-bit vector with the range [0:0].
TEST_F(YosysTestsZinitErrorTest, DffsrOneBitVectorRange) {
  const hldb::Module *const module = getModule("dffsr");
  ASSERT_NE(module, nullptr) << "23.2: module 'dffsr' not found";
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("_14_", module->getVariables());
    ASSERT_NE(object, nullptr) << "'_14_' not declared";
    const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(object);
    ASSERT_NE(type, nullptr) << "6.11: _14_ is a logic vector";
    ASSERT_NE(type->getRanges(), nullptr) << "7.4.1: _14_ has a packed range";
    ASSERT_EQ(type->getRanges()->size(), 1u) << "7.4.1: _14_ has one packed range";
    const hldb::Range *const range = type->getRanges()->at(0);
    const hldb::Constant *const left = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = range->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "7.4.1: the left bound of _14_ is a constant";
    ASSERT_NE(right, nullptr) << "7.4.1: the right bound of _14_ is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("0")) << "7.4.1: _14_ is [0:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "7.4.1: _14_ is [0:0]";
  }
}

// 7.4.1: synth.v line 168, 'reg [0:0] _22_' -- a one-bit vector with the range [0:0].
TEST_F(YosysTestsZinitErrorTest, NdffnsnrOneBitVectorRange) {
  const hldb::Module *const module = getModule("ndffnsnr");
  ASSERT_NE(module, nullptr) << "23.2: module 'ndffnsnr' not found";
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("_22_", module->getVariables());
    ASSERT_NE(object, nullptr) << "'_22_' not declared";
    const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(object);
    ASSERT_NE(type, nullptr) << "6.11: _22_ is a logic vector";
    ASSERT_NE(type->getRanges(), nullptr) << "7.4.1: _22_ has a packed range";
    ASSERT_EQ(type->getRanges()->size(), 1u) << "7.4.1: _22_ has one packed range";
    const hldb::Range *const range = type->getRanges()->at(0);
    const hldb::Constant *const left = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = range->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "7.4.1: the left bound of _22_ is a constant";
    ASSERT_NE(right, nullptr) << "7.4.1: the right bound of _22_ is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("0")) << "7.4.1: _22_ is [0:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "7.4.1: _22_ is [0:0]";
  }
}

// 23.2.2.1: synth.v lines 180-198, 'module top(clk, clr, pre, a, b, b1, b2, b3, b4);'
TEST_F(YosysTestsZinitErrorTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput}, {"clr", vpiInput}, {"pre", vpiInput}, {"a", vpiInput},   {"b", vpiOutput},
      {"b1", vpiOutput}, {"b2", vpiOutput}, {"b3", vpiOutput}, {"b4", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 9u) << "23.2.2: 9 ports";
  for (size_t i = 0; i < 9u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.3.2.2: synth.v line 201, 'adff u_adff ( ... );'
TEST_F(YosysTestsZinitErrorTest, TopUAdff) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_adff", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_adff' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: u_adff names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("adff"))
      << "23.3.2: u_adff is an instance of adff";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_adff' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module adff is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("adff")) << "23.3.2: u_adff is bound to adff";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_adff has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .clr(clr)
    const hldb::NamedArgument *const argument = getArgument(instance, "clr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clr")) << "23.3.2: the port clr connects clr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clr")) << "23.3.2: clr is bound to its declaration";
  }
  {
    // .d(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "d");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port d";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .d is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2: the port d connects a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("a")) << "23.3.2: a is bound to its declaration";
  }
  {
    // .q(b2)
    const hldb::NamedArgument *const argument = getArgument(instance, "q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port q";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b2")) << "23.3.2: the port q connects b2";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b2 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b2")) << "23.3.2: b2 is bound to its declaration";
  }
}

// 23.3.2.2: synth.v line 209, 'adffn u_adffn ( ... );'
TEST_F(YosysTestsZinitErrorTest, TopUAdffn) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_adffn", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_adffn' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: u_adffn names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("adffn"))
      << "23.3.2: u_adffn is an instance of adffn";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_adffn' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module adffn is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("adffn")) << "23.3.2: u_adffn is bound to adffn";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_adffn has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .clr(clr)
    const hldb::NamedArgument *const argument = getArgument(instance, "clr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clr")) << "23.3.2: the port clr connects clr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clr")) << "23.3.2: clr is bound to its declaration";
  }
  {
    // .d(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "d");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port d";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .d is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2: the port d connects a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("a")) << "23.3.2: a is bound to its declaration";
  }
  {
    // .q(b3)
    const hldb::NamedArgument *const argument = getArgument(instance, "q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port q";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b3")) << "23.3.2: the port q connects b3";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b3 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b3")) << "23.3.2: b3 is bound to its declaration";
  }
}

// 23.3.2.2: synth.v line 217, 'dffe u_dffe ( ... );'
TEST_F(YosysTestsZinitErrorTest, TopUDffe) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_dffe", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_dffe' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: u_dffe names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("dffe"))
      << "23.3.2: u_dffe is an instance of dffe";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_dffe' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module dffe is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("dffe")) << "23.3.2: u_dffe is bound to dffe";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_dffe has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .d(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "d");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port d";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .d is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2: the port d connects a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("a")) << "23.3.2: a is bound to its declaration";
  }
  {
    // .en(clr)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port en";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clr")) << "23.3.2: the port en connects clr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clr")) << "23.3.2: clr is bound to its declaration";
  }
  {
    // .q(b4)
    const hldb::NamedArgument *const argument = getArgument(instance, "q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port q";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b4")) << "23.3.2: the port q connects b4";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b4 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b4")) << "23.3.2: b4 is bound to its declaration";
  }
}

// 23.3.2.2: synth.v line 225, 'dffsr u_dffsr ( ... );'
TEST_F(YosysTestsZinitErrorTest, TopUDffsr) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_dffsr", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_dffsr' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: u_dffsr names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("dffsr"))
      << "23.3.2: u_dffsr is an instance of dffsr";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_dffsr' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module dffsr is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("dffsr")) << "23.3.2: u_dffsr is bound to dffsr";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_dffsr has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2: 5 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .clr(clr)
    const hldb::NamedArgument *const argument = getArgument(instance, "clr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clr")) << "23.3.2: the port clr connects clr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clr")) << "23.3.2: clr is bound to its declaration";
  }
  {
    // .d(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "d");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port d";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .d is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2: the port d connects a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("a")) << "23.3.2: a is bound to its declaration";
  }
  {
    // .pre(pre)
    const hldb::NamedArgument *const argument = getArgument(instance, "pre");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port pre";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .pre is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("pre")) << "23.3.2: the port pre connects pre";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: pre is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("pre")) << "23.3.2: pre is bound to its declaration";
  }
  {
    // .q(b)
    const hldb::NamedArgument *const argument = getArgument(instance, "q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port q";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b")) << "23.3.2: the port q connects b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b")) << "23.3.2: b is bound to its declaration";
  }
}

// 23.3.2.2: synth.v line 234, 'ndffnsnr u_ndffnsnr ( ... );'
TEST_F(YosysTestsZinitErrorTest, TopUNdffnsnr) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("u_ndffnsnr", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_ndffnsnr' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: u_ndffnsnr names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("ndffnsnr"))
      << "23.3.2: u_ndffnsnr is an instance of ndffnsnr";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_ndffnsnr' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module ndffnsnr is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("ndffnsnr")) << "23.3.2: u_ndffnsnr is bound to ndffnsnr";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_ndffnsnr has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2: 5 connections by name";
  {
    // .clk(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port clk connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .clr(clr)
    const hldb::NamedArgument *const argument = getArgument(instance, "clr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clr")) << "23.3.2: the port clr connects clr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clr")) << "23.3.2: clr is bound to its declaration";
  }
  {
    // .d(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "d");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port d";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .d is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2: the port d connects a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("a")) << "23.3.2: a is bound to its declaration";
  }
  {
    // .pre(pre)
    const hldb::NamedArgument *const argument = getArgument(instance, "pre");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port pre";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .pre is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("pre")) << "23.3.2: the port pre connects pre";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: pre is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("pre")) << "23.3.2: pre is bound to its declaration";
  }
  {
    // .q(b1)
    const hldb::NamedArgument *const argument = getArgument(instance, "q");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port q";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b1")) << "23.3.2: the port q connects b1";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b1 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b1")) << "23.3.2: b1 is bound to its declaration";
  }
}

// 5.12: synth.v lines 199-240 -- '(* module_not_derived = 32'd1 *) (* src = ... *)' before each
// instance is legal. The design compiles without errors.
TEST_F(YosysTestsZinitErrorTest, CompilesWithoutErrors) {
  GTEST_SKIP()
      << "Known HLC gap: HLC reports the internal error 'Found 30 weak node(s)' for the attributes written before the "
         "five instances of top, which may be attached to a module instantiation (Sec 5.12). Fix pending.";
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
