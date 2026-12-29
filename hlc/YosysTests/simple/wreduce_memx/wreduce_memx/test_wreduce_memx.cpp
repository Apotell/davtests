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

// Tests for tests/YosysTests/simple/wreduce_memx
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a dual-port memory, and its testbench.
// Source under test: tests/YosysTests/simple/common.v (59 lines), tests/YosysTests/simple/wreduce_memx/top.v
// (63 lines), tests/YosysTests/simple/wreduce_memx/testbench.v (79 lines); the lines checked are quoted with
// each test.
// (The original 'verify' run simulates top.v with testbench.v and common.v, and is compiled here as it is read
// there; the other runs synthesize top.v with Yosys and simulate the result. No run reads top_.v or
// testbench_.v, so they are not compiled.)
// Checked:
//   - 23.2.2.2, 6.7, 6.8: the ports and declarations of top
//   - 7.4: the memory ram
//   - 7.4.1: the [6:1] address ports of top and the [5:0] address variables of testbench connected to them
//   - 9.2.2, 22.6: the procedures of top, compiled without BUG
//   - 6.7, 6.8: the declarations and initializers of testbench
//   - 23.3.2.2: uut, port_a_test and port_b_test connect by name
//   - 9.2.1, 9.2.2: the procedures of testbench and uut_mem_checker, with their statements
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure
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

class YosysTestsWreduceMemxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "wreduce_memx.hlc"}); }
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
TEST_F(YosysTestsWreduceMemxTest, TopPorts) {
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
TEST_F(YosysTestsWreduceMemxTest, TopDeclarations) {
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

// 7.4.1: top.v line 4, 'input [6:1] addr_a, addr_b' -- the ranges start at bit 1.
TEST_F(YosysTestsWreduceMemxTest, TopAddressRanges) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("addr_a", module->getNets());
    ASSERT_NE(object, nullptr) << "'addr_a' not declared";
    const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(object);
    ASSERT_NE(type, nullptr) << "6.11: addr_a is a logic vector";
    ASSERT_NE(type->getRanges(), nullptr) << "7.4.1: addr_a has a packed range";
    ASSERT_EQ(type->getRanges()->size(), 1u) << "7.4.1: addr_a has one packed range";
    const hldb::Range *const range = type->getRanges()->at(0);
    const hldb::Constant *const left = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = range->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "7.4.1: the left bound of addr_a is a constant";
    ASSERT_NE(right, nullptr) << "7.4.1: the right bound of addr_a is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("6")) << "7.4.1: addr_a is [6:1]";
    EXPECT_EQ(right->getDecompile(), std::string_view("1")) << "7.4.1: addr_a is [6:1]";
  }
  {
    const hldb::Net *const object = hldb::findByName<hldb::Net>("addr_b", module->getNets());
    ASSERT_NE(object, nullptr) << "'addr_b' not declared";
    const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(object);
    ASSERT_NE(type, nullptr) << "6.11: addr_b is a logic vector";
    ASSERT_NE(type->getRanges(), nullptr) << "7.4.1: addr_b has a packed range";
    ASSERT_EQ(type->getRanges()->size(), 1u) << "7.4.1: addr_b has one packed range";
    const hldb::Range *const range = type->getRanges()->at(0);
    const hldb::Constant *const left = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = range->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "7.4.1: the left bound of addr_b is a constant";
    ASSERT_NE(right, nullptr) << "7.4.1: the right bound of addr_b is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("6")) << "7.4.1: addr_b is [6:1]";
    EXPECT_EQ(right->getDecompile(), std::string_view("1")) << "7.4.1: addr_b is [6:1]";
  }
}

// 7.4.1, 23.3.3: testbench.v lines 20-21, 'reg [5:0] addr_a = 0;' -- uut connects these [5:0]
// variables to the [6:1] ports of top; the widths match, so bit 0 connects to bit 1.
TEST_F(YosysTestsWreduceMemxTest, TestbenchAddressRanges) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("addr_a", module->getVariables());
    ASSERT_NE(object, nullptr) << "'addr_a' not declared";
    const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(object);
    ASSERT_NE(type, nullptr) << "6.11: addr_a is a logic vector";
    ASSERT_NE(type->getRanges(), nullptr) << "7.4.1: addr_a has a packed range";
    ASSERT_EQ(type->getRanges()->size(), 1u) << "7.4.1: addr_a has one packed range";
    const hldb::Range *const range = type->getRanges()->at(0);
    const hldb::Constant *const left = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = range->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "7.4.1: the left bound of addr_a is a constant";
    ASSERT_NE(right, nullptr) << "7.4.1: the right bound of addr_a is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("5")) << "7.4.1: addr_a is [5:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "7.4.1: addr_a is [5:0]";
  }
  {
    const hldb::Variable *const object = hldb::findByName<hldb::Variable>("addr_b", module->getVariables());
    ASSERT_NE(object, nullptr) << "'addr_b' not declared";
    const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(object);
    ASSERT_NE(type, nullptr) << "6.11: addr_b is a logic vector";
    ASSERT_NE(type->getRanges(), nullptr) << "7.4.1: addr_b has a packed range";
    ASSERT_EQ(type->getRanges()->size(), 1u) << "7.4.1: addr_b has one packed range";
    const hldb::Range *const range = type->getRanges()->at(0);
    const hldb::Constant *const left = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const right = range->getRightExpr<hldb::Constant>();
    ASSERT_NE(left, nullptr) << "7.4.1: the left bound of addr_b is a constant";
    ASSERT_NE(right, nullptr) << "7.4.1: the right bound of addr_b is a constant";
    EXPECT_EQ(left->getDecompile(), std::string_view("5")) << "7.4.1: addr_b is [5:0]";
    EXPECT_EQ(right->getDecompile(), std::string_view("0")) << "7.4.1: addr_b is [5:0]";
  }
}

// 7.4: top.v line 9, 'reg [7:0] ram[63:0];'
TEST_F(YosysTestsWreduceMemxTest, TopRam) {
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
TEST_F(YosysTestsWreduceMemxTest, TopProcedures) {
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

// 6.7, 6.8: testbench.v lines 2 and 18-27 -- the regs and 'wire [7:0] q_a,q_b;'
TEST_F(YosysTestsWreduceMemxTest, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("q_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'q_a' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: q_a is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: q_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("q_a", module->getVariables()), nullptr)
        << "6.5: q_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("q_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'q_b' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: q_b is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: q_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("q_b", module->getVariables()), nullptr)
        << "6.5: q_b is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("data_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'data_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: data_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("data_a", module->getNets()), nullptr)
        << "6.5: data_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("data_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'data_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: data_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("data_b", module->getNets()), nullptr)
        << "6.5: data_b is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("addr_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'addr_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 6u) << "6.9.1: addr_a is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("addr_a", module->getNets()), nullptr)
        << "6.5: addr_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("addr_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'addr_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 6u) << "6.9.1: addr_b is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("addr_b", module->getNets()), nullptr)
        << "6.5: addr_b is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("we_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'we_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: we_a is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("we_a", module->getNets()), nullptr) << "6.5: we_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("we_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'we_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: we_b is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("we_b", module->getNets()), nullptr) << "6.5: we_b is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("re_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 're_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: re_a is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("re_a", module->getNets()), nullptr) << "6.5: re_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("re_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 're_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: re_b is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("re_b", module->getNets()), nullptr) << "6.5: re_b is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("mem_init", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'mem_init' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: mem_init is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("mem_init", module->getNets()), nullptr)
        << "6.5: mem_init is a variable, not a net";
  }
}

// 6.8: testbench.v lines 18-27 -- every reg but clk is declared with an initial value.
TEST_F(YosysTestsWreduceMemxTest, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("data_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'data_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: data_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: data_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("data_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'data_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: data_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: data_b is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("addr_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'addr_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: addr_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: addr_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("addr_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'addr_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: addr_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: addr_b is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("we_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'we_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: we_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: we_a is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("we_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'we_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: we_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: we_b is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("re_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 're_a' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: re_a has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: re_a is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("re_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 're_b' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: re_b has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: re_b is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("mem_init", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'mem_init' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: mem_init has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: mem_init is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2.2: testbench.v lines 29-41, 'top uut ( .data_a(data_a), ..., .q_b(q_b) );'
TEST_F(YosysTestsWreduceMemxTest, TestbenchUut) {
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
  ASSERT_EQ(instance->getArguments()->size(), 11u) << "23.3.2: 11 connections by name";
  {
    // .data_a(data_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "data_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port data_a";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .data_a is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("data_a")) << "23.3.2: the port data_a connects data_a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: data_a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("data_a")) << "23.3.2: data_a is bound to its declaration";
  }
  {
    // .data_b(data_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "data_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port data_b";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .data_b is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("data_b")) << "23.3.2: the port data_b connects data_b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: data_b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("data_b")) << "23.3.2: data_b is bound to its declaration";
  }
  {
    // .addr_a(addr_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "addr_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port addr_a";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .addr_a is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("addr_a")) << "23.3.2: the port addr_a connects addr_a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: addr_a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("addr_a")) << "23.3.2: addr_a is bound to its declaration";
  }
  {
    // .addr_b(addr_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "addr_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port addr_b";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .addr_b is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("addr_b")) << "23.3.2: the port addr_b connects addr_b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: addr_b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("addr_b")) << "23.3.2: addr_b is bound to its declaration";
  }
  {
    // .we_a(we_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "we_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port we_a";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .we_a is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("we_a")) << "23.3.2: the port we_a connects we_a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: we_a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("we_a")) << "23.3.2: we_a is bound to its declaration";
  }
  {
    // .we_b(we_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "we_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port we_b";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .we_b is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("we_b")) << "23.3.2: the port we_b connects we_b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: we_b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("we_b")) << "23.3.2: we_b is bound to its declaration";
  }
  {
    // .re_a(re_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "re_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port re_a";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .re_a is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("re_a")) << "23.3.2: the port re_a connects re_a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: re_a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("re_a")) << "23.3.2: re_a is bound to its declaration";
  }
  {
    // .re_b(re_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "re_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port re_b";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .re_b is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("re_b")) << "23.3.2: the port re_b connects re_b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: re_b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("re_b")) << "23.3.2: re_b is bound to its declaration";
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
    // .q_a(q_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "q_a");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port q_a";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q_a is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("q_a")) << "23.3.2: the port q_a connects q_a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: q_a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("q_a")) << "23.3.2: q_a is bound to its declaration";
  }
  {
    // .q_b(q_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "q_b");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port q_b";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .q_b is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("q_b")) << "23.3.2: the port q_b connects q_b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: q_b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("q_b")) << "23.3.2: q_b is bound to its declaration";
  }
}

// 9.2.1, 9.2.2, 9.4.2: testbench.v lines 4-62 -- the clock, the stimulus, and an always procedure on
// 'posedge addr_a', an edge of the least significant bit of addr_a.
TEST_F(YosysTestsWreduceMemxTest, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin #5 clk = 0; repeat (10000) begin #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
      "always @(posedge clk) begin #3; data_a <= (data_a + 17); data_b <= (data_b + 5); addr_a <= (addr_a +"
      " 1); addr_b <= (addr_b + 1); end",
      "always @(posedge addr_a) begin #10; if (addr_a > 6'h3E) mem_init <= 1; end",
      "always @(posedge clk) begin we_a <= !we_a; we_b <= !we_b; end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// 23.3.2.2: testbench.v line 64, 'uut_mem_checker port_a_test(.clk(clk), .init(mem_init), .en(!we_a), .A(q_a));'
TEST_F(YosysTestsWreduceMemxTest, TestbenchPortATest) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("port_a_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'port_a_test' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: port_a_test names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("uut_mem_checker"))
      << "23.3.2: port_a_test is an instance of uut_mem_checker";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'port_a_test' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module uut_mem_checker is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("uut_mem_checker"))
      << "23.3.2: port_a_test is bound to uut_mem_checker";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: port_a_test has no connection";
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
    // .init(mem_init)
    const hldb::NamedArgument *const argument = getArgument(instance, "init");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port init";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .init is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("mem_init")) << "23.3.2: the port init connects mem_init";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: mem_init is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("mem_init")) << "23.3.2: mem_init is bound to its declaration";
  }
  {
    // .en(!we_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port en";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("!we_a")) << "23.3.2: the port en connects !we_a";
  }
  {
    // .A(q_a)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("q_a")) << "23.3.2: the port A connects q_a";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: q_a is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("q_a")) << "23.3.2: q_a is bound to its declaration";
  }
}

// 23.3.2.2: testbench.v line 65, 'uut_mem_checker port_b_test(.clk(clk), .init(mem_init), .en(!we_b), .A(q_b));'
TEST_F(YosysTestsWreduceMemxTest, TestbenchPortBTest) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("port_b_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'port_b_test' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: port_b_test names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("uut_mem_checker"))
      << "23.3.2: port_b_test is an instance of uut_mem_checker";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'port_b_test' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module uut_mem_checker is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("uut_mem_checker"))
      << "23.3.2: port_b_test is bound to uut_mem_checker";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: port_b_test has no connection";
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
    // .init(mem_init)
    const hldb::NamedArgument *const argument = getArgument(instance, "init");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port init";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .init is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("mem_init")) << "23.3.2: the port init connects mem_init";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: mem_init is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("mem_init")) << "23.3.2: mem_init is bound to its declaration";
  }
  {
    // .en(!we_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "en");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port en";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .en is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("!we_b")) << "23.3.2: the port en connects !we_b";
  }
  {
    // .A(q_b)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("q_b")) << "23.3.2: the port A connects q_b";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: q_b is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("q_b")) << "23.3.2: q_b is bound to its declaration";
  }
}

// 23.2.2.2: testbench.v line 69, 'module uut_mem_checker(input clk, input init, input en, input
// [7:0] A);'
TEST_F(YosysTestsWreduceMemxTest, CheckerPorts) {
  const hldb::Module *const module = getModule("uut_mem_checker");
  ASSERT_NE(module, nullptr) << "module 'uut_mem_checker' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},
      {"init", vpiInput},
      {"en", vpiInput},
      {"A", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 9.2.2, 11.3.2: testbench.v lines 70-78 -- '==' and '===' bind tighter than '&', so the condition is
// '((en == 1) & (init == 1)) & (A === 8'bXXXXXXXX)'.
TEST_F(YosysTestsWreduceMemxTest, CheckerProcedure) {
  const hldb::Module *const module = getModule("uut_mem_checker");
  ASSERT_NE(module, nullptr) << "23.2: module 'uut_mem_checker' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: uut_mem_checker has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) begin #1; if (((en == 1) & (init == 1)) & (A === 8'bXXXXXXXX)) begin $display("
      "\"ERROR: ASSERTION FAILED in %m:\", $time, \" \", A); $stop; end end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of uut_mem_checker, each with its statements";
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsWreduceMemxTest, CheckerModules) {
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

// The design is legal: common.v, top.v and testbench.v compile without errors.
TEST_F(YosysTestsWreduceMemxTest, CompilesWithoutErrors) {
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
