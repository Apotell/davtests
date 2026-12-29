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

// Tests for tests/YosysTests/simple/ice40_dsp_mult_signed
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a signed multiply-accumulate, and its testbench.
// Source under test: tests/YosysTests/simple/common.v (59 lines),
// tests/YosysTests/simple/ice40_dsp_mult_signed/top.v (54 lines),
// tests/YosysTests/simple/ice40_dsp_mult_signed/testbench.v (81 lines); the lines checked are quoted with each
// test.
// (The original 'verify' run simulates top.v with testbench.v and common.v, and is compiled here as it is read
// there; the 'falsify' run defines BUG and is expected to fail, and the 'ice40_dsp' run synthesizes top.v for
// iCE40 and simulates the result.)
// Checked:
//   - 23.2.2, 6.7, 6.8: the ports and declarations of MACC, top, testbench and uut_macc_checker
//   - 6.8: which declarations are signed
//   - 9.2.2, 22.6: the procedures of MACC, testbench and uut_macc_checker, with their statements
//   - 23.3.2.2: u_MACC, uut_macc and macc_check connect by name
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure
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

class YosysTestsIce40DspMultSignedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ice40_dsp_mult_signed.hlc"}); }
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

// 23.2.2.1: top.v lines 1-8, 'module MACC (P, A, B, CARRYIN, CLK, RST);'
TEST_F(YosysTestsIce40DspMultSignedTest, MaccPorts) {
  const hldb::Module *const module = getModule("MACC");
  ASSERT_NE(module, nullptr) << "module 'MACC' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"P", vpiOutput}, {"A", vpiInput}, {"B", vpiInput}, {"CARRYIN", vpiInput}, {"CLK", vpiInput}, {"RST", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 6u) << "23.2.2: 6 ports";
  for (size_t i = 0; i < 6u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: top.v lines 3-10 -- 'output reg signed [31:0] P;', the input wires, 'reg signed
// [31:0] mult_reg;'
TEST_F(YosysTestsIce40DspMultSignedTest, MaccDeclarations) {
  const hldb::Module *const module = getModule("MACC");
  ASSERT_NE(module, nullptr) << "module 'MACC' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'A' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: A is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: A is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("A", module->getVariables()), nullptr)
        << "6.5: A is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'B' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: B is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: B is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("B", module->getVariables()), nullptr)
        << "6.5: B is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("CARRYIN", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'CARRYIN' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: CARRYIN is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: CARRYIN is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("CARRYIN", module->getVariables()), nullptr)
        << "6.5: CARRYIN is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("CLK", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'CLK' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: CLK is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: CLK is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("CLK", module->getVariables()), nullptr)
        << "6.5: CLK is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("RST", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'RST' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: RST is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: RST is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("RST", module->getVariables()), nullptr)
        << "6.5: RST is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("P", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'P' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: P is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("P", module->getNets()), nullptr) << "6.5: P is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("mult_reg", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'mult_reg' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 32u) << "6.9.1: mult_reg is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("mult_reg", module->getNets()), nullptr)
        << "6.5: mult_reg is a variable, not a net";
  }
}

// 6.8, 23.2.2.1: top.v lines 3-6 -- P, A, B and mult_reg are declared signed; CARRYIN is not.
TEST_F(YosysTestsIce40DspMultSignedTest, MaccSigned) {
  const hldb::Module *const module = getModule("MACC");
  ASSERT_NE(module, nullptr) << "23.2: module 'MACC' not found";
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("P", module->getVariables());
    ASSERT_NE(object, nullptr) << "'P' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'P' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: P is signed";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("mult_reg", module->getVariables());
    ASSERT_NE(object, nullptr) << "'mult_reg' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'mult_reg' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: mult_reg is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("A", module->getNets());
    ASSERT_NE(object, nullptr) << "'A' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'A' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: A is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("B", module->getNets());
    ASSERT_NE(object, nullptr) << "'B' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'B' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: B is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("CARRYIN", module->getNets());
    ASSERT_NE(object, nullptr) << "'CARRYIN' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'CARRYIN' has no type";
    EXPECT_FALSE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: CARRYIN is unsigned";
  }
}

// 9.2.2, 22.6: top.v lines 12-30 -- BUG is not defined, so 'P <= mult_reg + CARRYIN;' is compiled.
TEST_F(YosysTestsIce40DspMultSignedTest, MaccProcedures) {
  const hldb::Module *const module = getModule("MACC");
  ASSERT_NE(module, nullptr) << "23.2: module 'MACC' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: MACC has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge CLK) begin if (!RST) mult_reg <= 'b0; else mult_reg <= (A * B); end",
      "always @(posedge CLK) begin if (!RST) P <= 'b0; else P <= (mult_reg + CARRYIN); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of MACC, each with its statements";
}

// 23.2.2.2: top.v lines 35-42, the ports of top.
TEST_F(YosysTestsIce40DspMultSignedTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput}, {"rst", vpiInput}, {"a", vpiInput}, {"b", vpiInput}, {"carryin", vpiInput}, {"p", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 6u) << "23.2.2: 6 ports";
  for (size_t i = 0; i < 6u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.8, 23.2.2.2: top.v lines 36-41 -- a, b and p are declared signed.
TEST_F(YosysTestsIce40DspMultSignedTest, TopSigned) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("a", module->getNets());
    ASSERT_NE(object, nullptr) << "'a' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'a' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: a is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("b", module->getNets());
    ASSERT_NE(object, nullptr) << "'b' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'b' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: b is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("p", module->getNets());
    ASSERT_NE(object, nullptr) << "'p' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'p' has no type";
    EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: p is signed";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(object, nullptr) << "'clk' not declared";
    ASSERT_NE(hldb::getTypespec(object), nullptr) << "6.8: 'clk' has no type";
    EXPECT_FALSE(hldb::getSigned(hldb::getTypespec(object))) << "6.8: clk is unsigned";
  }
}

// 23.3.2.2: top.v lines 44-51, 'MACC u_MACC ( .P (p), .A (a), .B (b ), .CARRYIN (carryin ),
// .CLK (clk), .RST (rst) );'
TEST_F(YosysTestsIce40DspMultSignedTest, TopInstance) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_MACC", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_MACC' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: u_MACC names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("MACC"))
      << "23.3.2: u_MACC is an instance of MACC";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_MACC' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module MACC is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("MACC")) << "23.3.2: u_MACC is bound to MACC";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_MACC has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 6u) << "23.3.2: 6 connections by name";
  {
    // .P(p)
    const hldb::NamedArgument *const argument = getArgument(instance, "P");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port P";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .P is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("p")) << "23.3.2: the port P connects p";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: p is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("p")) << "23.3.2: p is bound to its declaration";
  }
  {
    // .A(a)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2: the port A connects a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("a")) << "23.3.2: a is bound to its declaration";
  }
  {
    // .B(b)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port B";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b")) << "23.3.2: the port B connects b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b")) << "23.3.2: b is bound to its declaration";
  }
  {
    // .CARRYIN(carryin)
    const hldb::NamedArgument *const argument = getArgument(instance, "CARRYIN");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CARRYIN";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CARRYIN is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("carryin"))
        << "23.3.2: the port CARRYIN connects carryin";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: carryin is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("carryin")) << "23.3.2: carryin is bound to its declaration";
  }
  {
    // .CLK(clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "CLK");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port CLK";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .CLK is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port CLK connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // .RST(rst)
    const hldb::NamedArgument *const argument = getArgument(instance, "RST");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port RST";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .RST is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("rst")) << "23.3.2: the port RST connects rst";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: rst is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("rst")) << "23.3.2: rst is bound to its declaration";
  }
}

// 6.7, 6.8: testbench.v lines 2 and 18-22 -- the regs and 'wire [31:0] p;'
TEST_F(YosysTestsIce40DspMultSignedTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("p", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'p' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: p is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 32u) << "6.9.1: p is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("p", module->getVariables()), nullptr)
        << "6.5: p is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("dinA", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'dinA' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: dinA is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("dinA", module->getNets()), nullptr) << "6.5: dinA is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("dinB", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'dinB' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 16u) << "6.9.1: dinB is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("dinB", module->getNets()), nullptr) << "6.5: dinB is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("carryin", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'carryin' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: carryin is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("carryin", module->getNets()), nullptr)
        << "6.5: carryin is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("rst", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'rst' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: rst is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("rst", module->getNets()), nullptr) << "6.5: rst is a variable, not a net";
  }
}

// 23.3.2.2: testbench.v lines 24-31, 'top uut_macc ( .p (p), .a (dinA), .b (dinB), .carryin
// (carryin ), .clk (clk), .rst (rst) );'
TEST_F(YosysTestsIce40DspMultSignedTest, TestbenchUut) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("uut_macc", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'uut_macc' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: uut_macc names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("top"))
      << "23.3.2: uut_macc is an instance of top";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'uut_macc' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module top is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("top")) << "23.3.2: uut_macc is bound to top";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: uut_macc has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 6u) << "23.3.2: 6 connections by name";
  {
    // .p(p)
    const hldb::NamedArgument *const argument = getArgument(instance, "p");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port p";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .p is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("p")) << "23.3.2: the port p connects p";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: p is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("p")) << "23.3.2: p is bound to its declaration";
  }
  {
    // .a(dinA)
    const hldb::NamedArgument *const argument = getArgument(instance, "a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port a";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .a is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("dinA")) << "23.3.2: the port a connects dinA";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: dinA is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("dinA")) << "23.3.2: dinA is bound to its declaration";
  }
  {
    // .b(dinB)
    const hldb::NamedArgument *const argument = getArgument(instance, "b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port b";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .b is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("dinB")) << "23.3.2: the port b connects dinB";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: dinB is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("dinB")) << "23.3.2: dinB is bound to its declaration";
  }
  {
    // .carryin(carryin)
    const hldb::NamedArgument *const argument = getArgument(instance, "carryin");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port carryin";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .carryin is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("carryin"))
        << "23.3.2: the port carryin connects carryin";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: carryin is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("carryin")) << "23.3.2: carryin is bound to its declaration";
  }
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
    // .rst(rst)
    const hldb::NamedArgument *const argument = getArgument(instance, "rst");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port rst";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rst is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("rst")) << "23.3.2: the port rst connects rst";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: rst is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("rst")) << "23.3.2: rst is bound to its declaration";
  }
}

// 23.3.2.2: testbench.v line 64, 'uut_macc_checker macc_check(.clk(clk), .A(dinA), .B(dinB),
// .C(carryin), .P(p));'
TEST_F(YosysTestsIce40DspMultSignedTest, TestbenchChecker) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("macc_check", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'macc_check' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: macc_check names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("uut_macc_checker"))
      << "23.3.2: macc_check is an instance of uut_macc_checker";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'macc_check' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module uut_macc_checker is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("uut_macc_checker"))
      << "23.3.2: macc_check is bound to uut_macc_checker";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: macc_check has no connection";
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
    // .A(dinA)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("dinA")) << "23.3.2: the port A connects dinA";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: dinA is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("dinA")) << "23.3.2: dinA is bound to its declaration";
  }
  {
    // .B(dinB)
    const hldb::NamedArgument *const argument = getArgument(instance, "B");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port B";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .B is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("dinB")) << "23.3.2: the port B connects dinB";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: dinB is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("dinB")) << "23.3.2: dinB is bound to its declaration";
  }
  {
    // .C(carryin)
    const hldb::NamedArgument *const argument = getArgument(instance, "C");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port C";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .C is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("carryin")) << "23.3.2: the port C connects carryin";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: carryin is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("carryin")) << "23.3.2: carryin is bound to its declaration";
  }
  {
    // .P(p)
    const hldb::NamedArgument *const argument = getArgument(instance, "P");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port P";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .P is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("p")) << "23.3.2: the port P connects p";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: p is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("p")) << "23.3.2: p is bound to its declaration";
  }
}

// 9.2.1, 9.4: testbench.v lines 4-62 -- the clock and the stimulus; '#5 @(posedge clk);' and 'repeat
// (10) @(posedge clk);' wait on event controls with no statement.
TEST_F(YosysTestsIce40DspMultSignedTest, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin #5 clk = 0; repeat (10000) begin #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
      "initial begin rst <= 0; #5 rst <= 1; #5 @(posedge clk); dinA <= 38; dinB <= 22; carryin <= 1; repeat"
      " (10) @(posedge clk); dinA <= 0; dinB <= 0; carryin <= 0; repeat (10) @(posedge clk); dinA <= 33; di"
      "nB <= 12; carryin <= 0; repeat (10) @(posedge clk); dinA <= 0; dinB <= 0; carryin <= 0; end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// 23.2.2.2: testbench.v line 69, 'module uut_macc_checker(input clk, input [15:0] A, input [15:0]
// B, input C, input [31:0] P);'
TEST_F(YosysTestsIce40DspMultSignedTest, CheckerPorts) {
  const hldb::Module *const module = getModule("uut_macc_checker");
  ASSERT_NE(module, nullptr) << "module 'uut_macc_checker' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput}, {"A", vpiInput}, {"B", vpiInput}, {"C", vpiInput}, {"P", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 5u) << "23.2.2: 5 ports";
  for (size_t i = 0; i < 5u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 9.2.2: testbench.v lines 71-80 -- the always procedure of uut_macc_checker, with its statements.
TEST_F(YosysTestsIce40DspMultSignedTest, CheckerProcedure) {
  const hldb::Module *const module = getModule("uut_macc_checker");
  ASSERT_NE(module, nullptr) << "23.2: module 'uut_macc_checker' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: uut_macc_checker has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin #20 p <= ((A * B) + C); if (P != p) begin $display(\"ERROR: ASSERTION FA"
      "ILED in %m:\", $time, \" \", P, \" \", p); $stop; end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of uut_macc_checker, each with its statements";
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsIce40DspMultSignedTest, CheckerModules) {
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

// The design is legal: common.v, top.v and testbench.v compile without errors. (HLC's
// warnings that unsigned testbench signals connect to signed ports are advisory and not
// checked.)
TEST_F(YosysTestsIce40DspMultSignedTest, CompilesWithoutErrors) {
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
