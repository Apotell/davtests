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

// Tests for tests/YosysTests/regression/issue_00737
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: attributes on a cell instance, with an empty port connection.
// Source under test: tests/YosysTests/regression/issue_00737/top.v (20 lines); the lines checked are quoted
// with each test.
// (The original flow reads top.v with 'read_verilog -dump_ast1' alone and checks its log; top.v is compiled
// alone here. SB_LUT4 comes from the Yosys iCE40 simulation library, which is not in the tree; its instance is
// checked as written, and HLC's report that it is not defined is not checked.)
// (The HLDB model has no attribute relation on a module instance, so the attributes (* A=2 *) and (* B=j+1 *)
// written before the instance are not checked.)
// Checked:
//   - 23.2.2.2, 6.7: the ports of top
//   - 6.20.4: the local parameter j
//   - 23.3.2.2, 23.10.2.2: the SB_LUT4 instance as written, with its LUT_INIT override and unconnected ports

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
#include <hldb/parameter.h>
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

class YosysTestsIssue00737Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00737.hlc"}); }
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

// 23.2.2.2: top.v lines 1-4, 'module top ( input wire iw, output wire ow );'
TEST_F(YosysTestsIssue00737Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"iw", vpiInput},
      {"ow", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: 2 ports";
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v lines 2-3 -- the ports are wires.
TEST_F(YosysTestsIssue00737Test, TopNets) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("iw", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'iw' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: iw is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: iw is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("iw", module->getVariables()), nullptr)
        << "6.5: iw is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("ow", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'ow' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: ow is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: ow is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("ow", module->getVariables()), nullptr)
        << "6.5: ow is a net, not a variable";
  }
}

// 6.20.4: top.v line 6, 'localparam j = 2;'
TEST_F(YosysTestsIssue00737Test, TopLocalParameter) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"j", "2"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_TRUE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 23.3.2.2, 23.10.2.2: top.v lines 10-18, 'SB_LUT4 #( .LUT_INIT(16'h0001) ) test_I ( .I0(iw), .I1(),
// .I2(), .I3(), .O(ow) );' -- SB_LUT4 is not compiled; .I1() .I2() .I3() leave the ports
// unconnected.
TEST_F(YosysTestsIssue00737Test, TopInstance) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("test_I", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'test_I' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: test_I names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_LUT4"))
      << "23.3.2: test_I is an instance of SB_LUT4";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: test_I has no parameter override";
  ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: test_I overrides 1 parameter";
  {
    // #(.LUT_INIT(16'h0001))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "LUT_INIT") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: test_I overrides LUT_INIT";
    EXPECT_EQ(text(found->getRhs()), std::string_view("16'h0001")) << "23.10.2.2: .LUT_INIT(16'h0001)";
  }
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: test_I has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2: 5 connections by name";
  {
    // .I0(iw)
    const hldb::NamedArgument *const argument = getArgument(instance, "I0");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I0";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I0 is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("iw")) << "23.3.2: the port I0 connects iw";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: iw is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("iw")) << "23.3.2: iw is bound to its declaration";
  }
  {
    // .I1()
    const hldb::NamedArgument *const argument = getArgument(instance, "I1");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I1";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I1 is a connection by name";
    EXPECT_EQ(argument->getHighConn(), nullptr) << "23.3.2.2: .I1() leaves I1 unconnected";
  }
  {
    // .I2()
    const hldb::NamedArgument *const argument = getArgument(instance, "I2");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I2";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I2 is a connection by name";
    EXPECT_EQ(argument->getHighConn(), nullptr) << "23.3.2.2: .I2() leaves I2 unconnected";
  }
  {
    // .I3()
    const hldb::NamedArgument *const argument = getArgument(instance, "I3");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port I3";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .I3 is a connection by name";
    EXPECT_EQ(argument->getHighConn(), nullptr) << "23.3.2.2: .I3() leaves I3 unconnected";
  }
  {
    // .O(ow)
    const hldb::NamedArgument *const argument = getArgument(instance, "O");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .O is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("ow")) << "23.3.2: the port O connects ow";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: ow is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("ow")) << "23.3.2: ow is bound to its declaration";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
