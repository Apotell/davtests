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

// Tests for tests/YosysTests/regression/issue_00582
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a generated design that instantiates a module defined nowhere.
// Source under test: tests/YosysTests/regression/issue_00582/top.v (1277 lines); the lines checked are quoted
// with each test.
// (The original flow runs Yosys on top.v alone and expects it to stop with an error before anything is
// simulated; top.v is compiled alone here, as it is read there.)
// (The iCE40 cells SB_* come from the Yosys iCE40 simulation library, which is not in the tree; HLC's reports
// that they are not defined are not checked. STEN is not one of them: it is defined nowhere.)
// Checked:
//   - 23.2: every module of the file is defined
//   - 23.2.2.2: the ports of main
//   - 23.3.2.2: the instances inst42, inst47 and inst49 of main, connected by name
//   - 10.3.2: the continuous assignment of main
//   - 23.3.2: the undefined module STEN (line 514) is reported

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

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
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsIssue00582Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00582.hlc"}); }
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

// 23.2: top.v -- the 48 modules of the file are defined.
TEST_F(YosysTestsIssue00582Test, AllModulesAreDefined) {
  for (std::string_view name : {"FullAdder",
                                "Add5Cout",
                                "Register5CE",
                                "Counter5CE",
                                "Mux2",
                                "Mux2x8",
                                "Add8",
                                "Register8R",
                                "Counter8R",
                                "EQ8",
                                "Decode1028",
                                "Counter8Mod103COUT",
                                "Add4Cout",
                                "Register4CE",
                                "Counter4CE",
                                "Register8CE",
                                "PIPO8CE",
                                "Or2",
                                "And2",
                                "FixedLSL16_8",
                                "Add16",
                                "FixedLSR16_11",
                                "And2x16",
                                "FixedLSR16_5",
                                "Register9CE",
                                "PISO9CE",
                                "main",
                                "coreir_zext",
                                "corebit_and",
                                "corebit_const",
                                "coreir_const",
                                "coreir_reg",
                                "coreir_add",
                                "coreir_eq",
                                "corebit_not",
                                "renamedForReduce_opAdd8_I0_In_Bits_8___I1_In_Bits_8___O_Out_Bits_8___",
                                "reduceParallelPower2Inputs_U2",
                                "reduceParallel_U1",
                                "coreir_mem",
                                "coreir_mux",
                                "linebuffer_U3",
                                "reg_U8",
                                "coreir_const80",
                                "reg_U14",
                                "counter_U6",
                                "reg_U7",
                                "rowbuffer_U4",
                                "linebuffer_U0"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 23.2.2.2: top.v line 410, 'module main (output [4:0] J3, input  CLKIN);'
TEST_F(YosysTestsIssue00582Test, MainPorts) {
  const hldb::Module *const module = getModule("main");
  ASSERT_NE(module, nullptr) << "module 'main' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"J3", vpiOutput},
      {"CLKIN", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: 2 ports";
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.3.2.2: top.v line 509, 'FixedLSR16_11 inst42 (.I(inst43_O), .O(inst42_O));'
TEST_F(YosysTestsIssue00582Test, MainInst42) {
  const hldb::Module *const module = getModule("main");
  ASSERT_NE(module, nullptr) << "23.2: module 'main' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst42", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst42' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst42 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("FixedLSR16_11"))
      << "23.3.2: inst42 is an instance of FixedLSR16_11";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'inst42' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module FixedLSR16_11 is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("FixedLSR16_11"))
      << "23.3.2: inst42 is bound to FixedLSR16_11";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst42 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by name";
  {
    // .I(inst43_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "I");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst43_O")) << "23.3.2: the port I connects inst43_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst43_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst43_O")) << "23.3.2: inst43_O is bound to its declaration";
  }
  {
    // .O(inst42_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst42_O")) << "23.3.2: the port O connects inst42_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst42_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst42_O")) << "23.3.2: inst42_O is bound to its declaration";
  }
}

// 23.3.2.2: top.v line 512, 'Add16 inst47 (.I0(inst42_O), .I1(inst44_O), .O(inst47_O));'
TEST_F(YosysTestsIssue00582Test, MainInst47) {
  const hldb::Module *const module = getModule("main");
  ASSERT_NE(module, nullptr) << "23.2: module 'main' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst47", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst47' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst47 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("Add16"))
      << "23.3.2: inst47 is an instance of Add16";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'inst47' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module Add16 is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("Add16")) << "23.3.2: inst47 is bound to Add16";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst47 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2: 3 connections by name";
  {
    // .I0(inst42_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst42_O")) << "23.3.2: the port I0 connects inst42_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst42_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst42_O")) << "23.3.2: inst42_O is bound to its declaration";
  }
  {
    // .I1(inst44_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst44_O")) << "23.3.2: the port I1 connects inst44_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst44_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst44_O")) << "23.3.2: inst44_O is bound to its declaration";
  }
  {
    // .O(inst47_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst47_O")) << "23.3.2: the port O connects inst47_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst47_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst47_O")) << "23.3.2: inst47_O is bound to its declaration";
  }
}

// 23.3.2.2: top.v line 514, 'STEN inst49 (.I({{{inst48_O[7],...,inst48_O[0]}}}), .O(inst49_O));'
// -- STEN is defined nowhere; the instance is kept as written.
TEST_F(YosysTestsIssue00582Test, MainInst49) {
  const hldb::Module *const module = getModule("main");
  ASSERT_NE(module, nullptr) << "23.2: module 'main' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("inst49", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'inst49' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: inst49 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("STEN"))
      << "23.3.2: inst49 is an instance of STEN";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: inst49 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by name";
  {
    // .I({{{inst48_O[7],inst48_O[6],inst48_O[5],inst48_O[4],inst48_O[3],inst48_O[2],inst48_O[1],inst48_O[0]}}})
    const hldb::NamedArgument *const argument = getArgument(instance, "I");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I is a connection by name";
    EXPECT_EQ(
        text(argument->getHighConn()),
        std::string_view(
            "{{{inst48_O[7],inst48_O[6],inst48_O[5],inst48_O[4],inst48_O[3],inst48_O[2],inst48_O[1],inst48_O[0]}}}"))
        << "23.3.2: the port I connects "
           "{{{inst48_O[7],inst48_O[6],inst48_O[5],inst48_O[4],inst48_O[3],inst48_O[2],inst48_O[1],inst48_O[0]}}}";
  }
  {
    // .O(inst49_O)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("inst49_O")) << "23.3.2: the port O connects inst49_O";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: inst49_O is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("inst49_O")) << "23.3.2: inst49_O is bound to its declaration";
  }
}

// 10.3.2: top.v line 516, 'assign J3 = {inst50_O,inst39_O,inst35_O,inst34_O,inst32_COUT};'
TEST_F(YosysTestsIssue00582Test, MainContinuousAssignment) {
  const hldb::Module *const module = getModule("main");
  ASSERT_NE(module, nullptr) << "23.2: module 'main' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: main has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "J3 = {inst50_O,inst39_O,inst35_O,inst34_O,inst32_COUT}",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of main, each 'target = value'";
}

// 23.3.2: top.v line 514, 'STEN inst49 (...)' -- the module STEN is defined nowhere, neither in the
// file nor in a library.
TEST_F(YosysTestsIssue00582Test, ReportsUndefinedModule) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("STEN"), 514, 1), nullptr)
      << "23.3.2: the module STEN instantiated at line 514 is not defined";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
