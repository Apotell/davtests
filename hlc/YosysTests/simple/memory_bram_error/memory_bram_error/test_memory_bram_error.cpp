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

// Tests for tests/YosysTests/simple/memory_bram_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a dual-port memory.
// Source under test: tests/YosysTests/simple/memory_bram_error/top.v (63 lines); the lines checked are quoted
// with each test.
// (The original flow reads top.v alone and runs memory_bram with a rules file it expects to be rejected:
// rules.v, a copy of top.v, which is not a rules file, or a file that does not exist; top.v is compiled alone
// here, as it is read there.)
// Checked:
//   - 23.2.2.2, 6.7, 6.8: the ports of top
//   - 7.4: the memory ram
//   - 9.2.2, 22.6: the two always procedures, with the statements compiled when BUG is not defined
//   - the design compiles without errors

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

class YosysTestsMemoryBramErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "memory_bram_error.hlc"}); }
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

// 23.2.2.2: top.v lines 1-7, the ports of top.
TEST_F(YosysTestsMemoryBramErrorTest, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"data_a", vpiInput}, {"data_b", vpiInput}, {"addr_a", vpiInput}, {"addr_b", vpiInput},
      {"we_a", vpiInput},   {"we_b", vpiInput},   {"re_a", vpiInput},   {"re_b", vpiInput},
      {"clk", vpiInput},    {"q_a", vpiOutput},   {"q_b", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 11u) << "23.2.2: 11 ports";
  for (size_t i = 0; i < 11u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: top.v lines 3-6 -- the inputs are wires; 'output reg [7:0] q_a, q_b'
TEST_F(YosysTestsMemoryBramErrorTest, TopDeclarations) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_a' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: data_a is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_a", module->getVariables()), nullptr)
        << "6.5: data_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_b' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: data_b is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_b", module->getVariables()), nullptr)
        << "6.5: data_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_a' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: addr_a is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_a is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_a", module->getVariables()), nullptr)
        << "6.5: addr_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_b' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: addr_b is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_b is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_b", module->getVariables()), nullptr)
        << "6.5: addr_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("we_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'we_a' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: we_a is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: we_a is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("we_a", module->getVariables()), nullptr)
        << "6.5: we_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("we_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'we_b' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: we_b is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: we_b is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("we_b", module->getVariables()), nullptr)
        << "6.5: we_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("re_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 're_a' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: re_a is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: re_a is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("re_a", module->getVariables()), nullptr)
        << "6.5: re_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("re_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 're_b' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: re_b is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: re_b is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("re_b", module->getVariables()), nullptr)
        << "6.5: re_b is a net, not a variable";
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
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_a", module->getNets()), nullptr) << "6.5: q_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_b", module->getNets()), nullptr) << "6.5: q_b is a variable, not a net";
  }
}

// 7.4: top.v line 9, 'reg [7:0] ram[63:0];'
TEST_F(YosysTestsMemoryBramErrorTest, TopRam) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::Variable *const array = hldb::findByName<hldb::Variable>("ram", module->getVariables());
  ASSERT_NE(array, nullptr) << "7.4: the array ram is not declared";
  const hldb::ArrayTypespec *const type = hldb::getTypespec<hldb::ArrayTypespec>(array);
  ASSERT_NE(type, nullptr) << "7.4: ram is an unpacked array";
  ASSERT_NE(type->getRange(), nullptr) << "7.4: ram has no unpacked dimension";
  EXPECT_EQ(text(type->getRange()->getLeftExpr()), std::string_view("63")) << "7.4: the dimension [63:0]";
  EXPECT_EQ(text(type->getRange()->getRightExpr()), std::string_view("0")) << "7.4: the dimension [63:0]";
  const hldb::Typespec *const element = hldb::getTypespec(type->getElemTypespec());
  ASSERT_NE(element, nullptr) << "7.4: ram has no element type";
  EXPECT_EQ(hldb::getBitWidth(element).value_or(0), 8u) << "7.4: each element of ram is 8 bits wide";
}

// 9.2.2, 22.6: top.v lines 12-61 -- BUG is not defined, so the `ifndef BUG parts are compiled:
// each port writes ram and q, then reads ram when re_b is set.
TEST_F(YosysTestsMemoryBramErrorTest, TopProcedures) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: top has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin if (we_a) begin ram[addr_a] <= data_a; q_a <= data_a; end if (re_b) begi"
      "n q_a <= ram[addr_a]; end end",
      "always @(posedge clk) begin if (we_b) begin ram[addr_b] <= data_b; q_b <= data_b; end if (re_b) begi"
      "n q_b <= ram[addr_b]; end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of top, each with its statements";
}

// The design is legal: top.v compiles without errors.
TEST_F(YosysTestsMemoryBramErrorTest, CompilesWithoutErrors) {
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
