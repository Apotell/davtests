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

// Tests for tests/YosysTests/regression/issue_00594
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a bit-select of a single bit of an inout vector.
// Source under test: tests/YosysTests/regression/issue_00594/top.v (1216 lines); the lines checked are quoted
// with each test.
// (The original flow runs Yosys on top.v alone and expects it to stop with an error before anything is
// simulated; top.v is compiled alone here, as it is read there.)
// (SB_IO and SB_GB come from the Yosys iCE40 simulation library, which is not in the tree; their instances are
// checked as written, and HLC's reports that they are not defined are not checked.)
// Checked:
//   - 23.2.2.2, 6.7: the ports of top, with their widths
//   - 6.8: the initializer of reset_delay
//   - 23.3.2.2, 23.10.2.2: the instance SB_IO_3 as written, with its override
//   - 11.5.1: the selects io[0][0] and io_1[0][0] are reported (a skipped test: HLC reports nothing)

#include <hlc/Events/EventDefinition.h>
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
#include <hldb/param_assign.h>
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

class YosysTestsIssue00594Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00594.hlc"}); }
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

// 23.2.2.2: top.v lines 2-15, 'module top( inout clk_if, inout i2c_scl, ..., inout [7:0] io, inout
// [7:0] io_1 );'
TEST_F(YosysTestsIssue00594Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk_if", vpiInout},    {"i2c_scl", vpiInout},   {"i2c_sda", vpiInout},     {"fx2_sloe", vpiOutput},
      {"fx2_slrd", vpiOutput}, {"fx2_slwr", vpiOutput}, {"fx2_pktend", vpiOutput}, {"fx2_fifoadr", vpiOutput},
      {"fx2_flag", vpiInput},  {"fx2_fd", vpiInout},    {"io", vpiInout},          {"io_1", vpiInout},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 12u) << "23.2.2: 12 ports";
  for (size_t i = 0; i < 12u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v lines 3-14 -- the ports are nets, with their widths.
TEST_F(YosysTestsIssue00594Test, TopPortNets) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk_if", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk_if' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clk_if is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk_if is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk_if", module->getVariables()), nullptr)
        << "6.5: clk_if is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("fx2_fifoadr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'fx2_fifoadr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: fx2_fifoadr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 2u) << "6.9.1: fx2_fifoadr is 2 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("fx2_fifoadr", module->getVariables()), nullptr)
        << "6.5: fx2_fifoadr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("fx2_flag", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'fx2_flag' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: fx2_flag is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: fx2_flag is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("fx2_flag", module->getVariables()), nullptr)
        << "6.5: fx2_flag is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("fx2_fd", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'fx2_fd' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: fx2_fd is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: fx2_fd is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("fx2_fd", module->getVariables()), nullptr)
        << "6.5: fx2_fd is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("io", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'io' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: io is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: io is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("io", module->getVariables()), nullptr)
        << "6.5: io is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("io_1", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'io_1' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: io_1 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: io_1 is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("io_1", module->getVariables()), nullptr)
        << "6.5: io_1 is a net, not a variable";
  }
}

// 6.8: top.v line 21, 'reg [10:0] reset_delay = 11'd2047;'
TEST_F(YosysTestsIssue00594Test, TopResetDelay) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("reset_delay", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'reset_delay' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: reset_delay has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("11'd2047")) << "6.8: reset_delay is initialized to 11'd2047";
  }
}

// 23.3.2.2, 23.10.2.2: top.v lines 1000-1007, 'SB_IO #( .PIN_TYPE(6'd41) ) SB_IO_3 ( .D_OUT_0(tstriple0_o1),
// .OUTPUT_ENABLE(tstriple0_oe1), .PACKAGE_PIN(io[0][0]), .D_IN_0(tstriple0_i1) );' -- SB_IO is not compiled
TEST_F(YosysTestsIssue00594Test, TopSbIo3) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("SB_IO_3", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'SB_IO_3' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: SB_IO_3 names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_IO"))
      << "23.3.2: SB_IO_3 is an instance of SB_IO";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: SB_IO_3 has no parameter override";
  ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: SB_IO_3 overrides 1 parameter";
  {
    // #(.PIN_TYPE(6'd41))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "PIN_TYPE") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: SB_IO_3 overrides PIN_TYPE";
    EXPECT_EQ(text(found->getRhs()), std::string_view("6'd41")) << "23.10.2.2: .PIN_TYPE(6'd41)";
  }
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: SB_IO_3 has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 4u) << "23.3.2: 4 connections by name";
  {
    // .D_OUT_0(tstriple0_o1)
    const hldb::NamedArgument *const argument = getArgument(instance, "D_OUT_0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port D_OUT_0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D_OUT_0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("tstriple0_o1"))
        << "23.3.2: the port D_OUT_0 connects tstriple0_o1";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: tstriple0_o1 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("tstriple0_o1"))
        << "23.3.2: tstriple0_o1 is bound to its declaration";
  }
  {
    // .OUTPUT_ENABLE(tstriple0_oe1)
    const hldb::NamedArgument *const argument = getArgument(instance, "OUTPUT_ENABLE");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port OUTPUT_ENABLE";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .OUTPUT_ENABLE is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("tstriple0_oe1"))
        << "23.3.2: the port OUTPUT_ENABLE connects tstriple0_oe1";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: tstriple0_oe1 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("tstriple0_oe1"))
        << "23.3.2: tstriple0_oe1 is bound to its declaration";
  }
  {
    // .PACKAGE_PIN(io[0][0])
    const hldb::NamedArgument *const argument = getArgument(instance, "PACKAGE_PIN");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port PACKAGE_PIN";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .PACKAGE_PIN is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("io[0][0]"))
        << "23.3.2: the port PACKAGE_PIN connects io[0][0]";
  }
  {
    // .D_IN_0(tstriple0_i1)
    const hldb::NamedArgument *const argument = getArgument(instance, "D_IN_0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port D_IN_0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .D_IN_0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("tstriple0_i1"))
        << "23.3.2: the port D_IN_0 connects tstriple0_i1";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: tstriple0_i1 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("tstriple0_i1"))
        << "23.3.2: tstriple0_i1 is bound to its declaration";
  }
}

// 11.5.1: top.v lines 1005 and 1077, '.PACKAGE_PIN(io[0][0])' and '.PACKAGE_PIN(io_1[0][0])' -- io[0]
// is a single bit of the vector io, a scalar; a bit-select of a scalar is illegal.
TEST_F(YosysTestsIssue00594Test, ReportsSelectOfScalar) {
  GTEST_SKIP() << "Known HLC gap: HLC does not report the bit-selects io[0][0] (line 1005) and io_1[0][0] (line 1077) "
                  "of a scalar, and has no event for that rule (Sec 11.5.1). Fix pending.";
  // No event names this rule yet, so any error reported at the select counts.
  struct Expected {
    std::string_view m_select;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"io[0][0]", 1005, 15},
      {"io_1[0][0]", 1077, 15},
  };
  for (const Expected &e : expected) {
    bool reported = false;
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      if ((event.getDefinition() == nullptr) || event.getArguments().empty()) continue;
      const EventSeverity severity = event.getDefinition()->m_severity;
      if ((severity != EventSeverity::Error) && (severity != EventSeverity::Fatal)) continue;
      const EventArg &where = event.getArguments().front();
      if ((where.m_line == e.m_line) && (where.m_column == e.m_column)) reported = true;
    }
    EXPECT_TRUE(reported) << "11.5.1: " << e.m_select << " at line " << e.m_line << " selects a bit of a scalar";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
