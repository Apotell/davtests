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

// Tests for tests/YosysTests/regression/issue_00628
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: sixteen LUT cells configured from local parameters, and their testbench.
// Source under test: tests/YosysTests/regression/common.v (59 lines),
// tests/YosysTests/regression/issue_00628/top.v (33 lines),
// tests/YosysTests/regression/issue_00628/testbench.v (32 lines); the lines checked are quoted with each test.
// (The original flow synthesizes top.v with Yosys and simulates the result with testbench.v and common.v; the
// three files are compiled here, so the testbench has the modules it instantiates.)
// (SB_LUT4 comes from the Yosys iCE40 simulation library, which is not in the tree; its instances are checked
// as written, and HLC's reports that it is not defined are not checked.)
// Checked:
//   - 23.2.2.2: the ports of top
//   - 6.20.4: the local parameters KEEP and FLIP
//   - 23.3.2.2, 23.10.2.2: the sixteen SB_LUT4 instances as written, with their LUT_INIT overrides
//   - 28.4: the not gate
//   - 6.7, 6.8: the declarations and initializers of testbench
//   - 23.3.2: uut connects top by position, b1_test and b17_test connect assert_Z by name
//   - 9.2.1, 9.2.2: the procedures of testbench, with their statements
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure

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
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/primitive.h>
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

class YosysTestsIssue00628Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00628.hlc"}); }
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

// 23.2.2.2: top.v lines 1-8, 'module top ( input a, output zro_zro, zro_not, ..., output
// magic_inverter );'
TEST_F(YosysTestsIssue00628Test, TopPorts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"a", vpiInput},        {"zro_zro", vpiOutput},        {"zro_not", vpiOutput}, {"zro_buf", vpiOutput},
      {"zro_one", vpiOutput}, {"not_zro", vpiOutput},        {"not_not", vpiOutput}, {"not_buf", vpiOutput},
      {"not_one", vpiOutput}, {"buf_zro", vpiOutput},        {"buf_not", vpiOutput}, {"buf_buf", vpiOutput},
      {"buf_one", vpiOutput}, {"one_zro", vpiOutput},        {"one_not", vpiOutput}, {"one_buf", vpiOutput},
      {"one_one", vpiOutput}, {"magic_inverter", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 18u) << "23.2.2: 18 ports";
  for (size_t i = 0; i < 18u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.20.4: top.v lines 9-10, 'localparam [6:0] KEEP = 7'b1110001;', 'localparam [6:0] FLIP =
// 7'b1101010;'
TEST_F(YosysTestsIssue00628Test, TopLocalParameters) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"KEEP", "7'b1110001"},
      {"FLIP", "7'b1101010"},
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

// 23.3.2.2, 23.10.2.2: top.v lines 12-30 -- sixteen SB_LUT4 instances, each overriding LUT_INIT with a
// concatenation of KEEP and FLIP and connecting a to I0..I3 and one output to O (SB_LUT4 is not
// compiled).
TEST_F(YosysTestsIssue00628Test, TopLuts) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_init;
    std::string_view m_output;
  };
  const Expected expected[] = {
      {"magic_zro_zro", "{1'b0,KEEP,KEEP,1'b0}", "zro_zro"}, {"magic_zro_not", "{1'b0,KEEP,FLIP,1'b0}", "zro_not"},
      {"magic_zro_buf", "{1'b0,FLIP,KEEP,1'b0}", "zro_buf"}, {"magic_zro_one", "{1'b0,FLIP,FLIP,1'b0}", "zro_one"},
      {"magic_not_zro", "{1'b0,KEEP,FLIP,1'b1}", "not_zro"}, {"magic_not_not", "{1'b0,KEEP,KEEP,1'b1}", "not_not"},
      {"magic_not_buf", "{1'b0,FLIP,FLIP,1'b1}", "not_buf"}, {"magic_not_one", "{1'b0,FLIP,KEEP,1'b1}", "not_one"},
      {"magic_buf_zro", "{1'b1,FLIP,KEEP,1'b0}", "buf_zro"}, {"magic_buf_not", "{1'b1,FLIP,FLIP,1'b0}", "buf_not"},
      {"magic_buf_buf", "{1'b1,KEEP,KEEP,1'b0}", "buf_buf"}, {"magic_buf_one", "{1'b1,KEEP,FLIP,1'b0}", "buf_one"},
      {"magic_one_zro", "{1'b1,FLIP,FLIP,1'b1}", "one_zro"}, {"magic_one_not", "{1'b1,FLIP,KEEP,1'b1}", "one_not"},
      {"magic_one_buf", "{1'b1,KEEP,FLIP,1'b1}", "one_buf"}, {"magic_one_one", "{1'b1,KEEP,KEEP,1'b1}", "one_one"},
  };
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance =
        hldb::findByName<hldb::RefInstance>(e.m_instance, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "23.3.2: instance '" << e.m_instance << "' not found";
    ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: " << e.m_instance << " names no module";
    EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("SB_LUT4"))
        << "23.3.2: an instance of SB_LUT4";
    const hldb::ParamAssignCollection *const assigns = overrides(instance);
    ASSERT_NE(assigns, nullptr) << "23.10.2.2: " << e.m_instance << " has no parameter override";
    ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: " << e.m_instance << " overrides LUT_INIT";
    EXPECT_EQ(text(assigns->at(0)->getLhs()), std::string_view("LUT_INIT")) << "23.10.2.2: .LUT_INIT(...)";
    EXPECT_EQ(text(assigns->at(0)->getRhs()), e.m_init) << "23.10.2.2: the value of LUT_INIT of " << e.m_instance;
    ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: " << e.m_instance << " has no connection";
    ASSERT_EQ(instance->getArguments()->size(), 5u) << "23.3.2.2: five connections by name";
    for (std::string_view formal : {"I0", "I1", "I2", "I3"}) {
      const hldb::NamedArgument *const argument = getArgument(instance, formal);
      ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port " << formal;
      EXPECT_EQ(text(argument->getHighConn()), std::string_view("a")) << "23.3.2.2: ." << formal << "(a)";
    }
    const hldb::NamedArgument *const output = getArgument(instance, "O");
    ASSERT_NE(output, nullptr) << "23.3.2.2: no connection to the port O";
    EXPECT_EQ(text(output->getHighConn()), e.m_output) << "23.3.2.2: .O of " << e.m_instance;
    const hldb::Net *const net = hldb::getActual<hldb::Net>(output->getHighConn());
    ASSERT_NE(net, nullptr) << "23.3.2.2: " << e.m_output << " is not bound to its net";
    EXPECT_EQ(net->getName(), e.m_output) << "23.3.2.2: " << e.m_output << " is bound to the output port net";
  }
}

// 28.4: top.v line 32, 'not (magic_inverter, a);' -- a not gate: output first, then the input
TEST_F(YosysTestsIssue00628Test, TopNotGate) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  ASSERT_NE(module->getPrimitives(), nullptr) << "28.3: top has no gate";
  ASSERT_EQ(module->getPrimitives()->size(), 1u) << "28.3: top has one gate";
  const hldb::Primitive *const gate = module->getPrimitives()->at(0);
  EXPECT_EQ(gate->getPrimType(), vpiNotPrim) << "28.4: 'not' is a not gate";
  ASSERT_NE(gate->getPrimTerms(), nullptr) << "28.3: the gate has no terminal";
  ASSERT_EQ(gate->getPrimTerms()->size(), 2u) << "28.4: one output and one input";
  EXPECT_EQ(text(gate->getPrimTerms()->at(0)->getExpr()), std::string_view("magic_inverter")) << "28.4: the output";
  EXPECT_EQ(gate->getPrimTerms()->at(0)->getDirection(), vpiOutput) << "28.4: the first terminal is the output";
  EXPECT_EQ(text(gate->getPrimTerms()->at(1)->getExpr()), std::string_view("a")) << "28.4: the input";
  EXPECT_EQ(gate->getPrimTerms()->at(1)->getDirection(), vpiInput) << "28.4: the last terminal is the input";
}

// 6.7, 6.8: testbench.v lines 2 and 17-18, 'reg clk;', 'reg [4:0] i = 0;', 'wire b1,b2,...,b17;' -- the declarations of
// testbench.
TEST_F(YosysTestsIssue00628Test, TestbenchDeclarations) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b1", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b1' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b1 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b1 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b1", module->getVariables()), nullptr)
        << "6.5: b1 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b2", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b2' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b2 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b2 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b2", module->getVariables()), nullptr)
        << "6.5: b2 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b3", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b3' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b3 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b3 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b3", module->getVariables()), nullptr)
        << "6.5: b3 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b4", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b4' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b4 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b4 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b4", module->getVariables()), nullptr)
        << "6.5: b4 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b5", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b5' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b5 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b5 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b5", module->getVariables()), nullptr)
        << "6.5: b5 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b6", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b6' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b6 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b6 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b6", module->getVariables()), nullptr)
        << "6.5: b6 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b7", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b7' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b7 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b7 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b7", module->getVariables()), nullptr)
        << "6.5: b7 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b8", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b8' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b8 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b8 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b8", module->getVariables()), nullptr)
        << "6.5: b8 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b9", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b9' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b9 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b9 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b9", module->getVariables()), nullptr)
        << "6.5: b9 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b10", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b10' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b10 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b10 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b10", module->getVariables()), nullptr)
        << "6.5: b10 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b11", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b11' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b11 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b11 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b11", module->getVariables()), nullptr)
        << "6.5: b11 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b12", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b12' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b12 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b12 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b12", module->getVariables()), nullptr)
        << "6.5: b12 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b13", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b13' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b13 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b13 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b13", module->getVariables()), nullptr)
        << "6.5: b13 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b14", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b14' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b14 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b14 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b14", module->getVariables()), nullptr)
        << "6.5: b14 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b15", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b15' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b15 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b15 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b15", module->getVariables()), nullptr)
        << "6.5: b15 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b16", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b16' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b16 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b16 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b16", module->getVariables()), nullptr)
        << "6.5: b16 is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("b17", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'b17' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: b17 is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: b17 is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("b17", module->getVariables()), nullptr)
        << "6.5: b17 is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("clk", module->getNets()), nullptr) << "6.5: clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("i", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'i' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 5u) << "6.9.1: i is 5 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("i", module->getNets()), nullptr) << "6.5: i is a variable, not a net";
  }
}

// 6.8: testbench.v lines 2 and 17 -- the variables declared with an initial value.
TEST_F(YosysTestsIssue00628Test, TestbenchInitializers) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("i", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'i' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: i has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: i is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: clk is declared without an initializer";
  }
}

// 23.3.2: testbench.v line 26, 'top uut (clk,b1,b2,b3,...,b17);'
TEST_F(YosysTestsIssue00628Test, TestbenchUut) {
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
  ASSERT_EQ(instance->getArguments()->size(), 18u) << "23.3.2: 18 connections by position";
  {
    // clk (to a)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(0);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 0 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 0 has no port";
    EXPECT_EQ(low->getName(), std::string_view("a")) << "23.3.2.1: position 0 is the port a";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clk")) << "23.3.2: the port a connects clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clk")) << "23.3.2: clk is bound to its declaration";
  }
  {
    // b1 (to zro_zro)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 1 has no port";
    EXPECT_EQ(low->getName(), std::string_view("zro_zro")) << "23.3.2.1: position 1 is the port zro_zro";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b1")) << "23.3.2: the port zro_zro connects b1";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b1 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b1")) << "23.3.2: b1 is bound to its declaration";
  }
  {
    // b2 (to zro_not)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 2 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 2 has no port";
    EXPECT_EQ(low->getName(), std::string_view("zro_not")) << "23.3.2.1: position 2 is the port zro_not";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b2")) << "23.3.2: the port zro_not connects b2";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b2 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b2")) << "23.3.2: b2 is bound to its declaration";
  }
  {
    // b3 (to zro_buf)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(3);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 3 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 3 has no port";
    EXPECT_EQ(low->getName(), std::string_view("zro_buf")) << "23.3.2.1: position 3 is the port zro_buf";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b3")) << "23.3.2: the port zro_buf connects b3";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b3 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b3")) << "23.3.2: b3 is bound to its declaration";
  }
  {
    // b4 (to zro_one)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(4);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 4 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 4 has no port";
    EXPECT_EQ(low->getName(), std::string_view("zro_one")) << "23.3.2.1: position 4 is the port zro_one";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b4")) << "23.3.2: the port zro_one connects b4";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b4 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b4")) << "23.3.2: b4 is bound to its declaration";
  }
  {
    // b5 (to not_zro)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(5);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 5 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 5 has no port";
    EXPECT_EQ(low->getName(), std::string_view("not_zro")) << "23.3.2.1: position 5 is the port not_zro";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b5")) << "23.3.2: the port not_zro connects b5";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b5 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b5")) << "23.3.2: b5 is bound to its declaration";
  }
  {
    // b6 (to not_not)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(6);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 6 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 6 has no port";
    EXPECT_EQ(low->getName(), std::string_view("not_not")) << "23.3.2.1: position 6 is the port not_not";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b6")) << "23.3.2: the port not_not connects b6";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b6 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b6")) << "23.3.2: b6 is bound to its declaration";
  }
  {
    // b7 (to not_buf)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(7);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 7 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 7 has no port";
    EXPECT_EQ(low->getName(), std::string_view("not_buf")) << "23.3.2.1: position 7 is the port not_buf";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b7")) << "23.3.2: the port not_buf connects b7";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b7 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b7")) << "23.3.2: b7 is bound to its declaration";
  }
  {
    // b8 (to not_one)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(8);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 8 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 8 has no port";
    EXPECT_EQ(low->getName(), std::string_view("not_one")) << "23.3.2.1: position 8 is the port not_one";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b8")) << "23.3.2: the port not_one connects b8";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b8 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b8")) << "23.3.2: b8 is bound to its declaration";
  }
  {
    // b9 (to buf_zro)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(9);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 9 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 9 has no port";
    EXPECT_EQ(low->getName(), std::string_view("buf_zro")) << "23.3.2.1: position 9 is the port buf_zro";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b9")) << "23.3.2: the port buf_zro connects b9";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b9 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b9")) << "23.3.2: b9 is bound to its declaration";
  }
  {
    // b10 (to buf_not)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(10);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 10 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 10 has no port";
    EXPECT_EQ(low->getName(), std::string_view("buf_not")) << "23.3.2.1: position 10 is the port buf_not";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b10")) << "23.3.2: the port buf_not connects b10";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b10 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b10")) << "23.3.2: b10 is bound to its declaration";
  }
  {
    // b11 (to buf_buf)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(11);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 11 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 11 has no port";
    EXPECT_EQ(low->getName(), std::string_view("buf_buf")) << "23.3.2.1: position 11 is the port buf_buf";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b11")) << "23.3.2: the port buf_buf connects b11";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b11 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b11")) << "23.3.2: b11 is bound to its declaration";
  }
  {
    // b12 (to buf_one)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(12);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 12 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 12 has no port";
    EXPECT_EQ(low->getName(), std::string_view("buf_one")) << "23.3.2.1: position 12 is the port buf_one";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b12")) << "23.3.2: the port buf_one connects b12";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b12 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b12")) << "23.3.2: b12 is bound to its declaration";
  }
  {
    // b13 (to one_zro)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(13);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 13 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 13 has no port";
    EXPECT_EQ(low->getName(), std::string_view("one_zro")) << "23.3.2.1: position 13 is the port one_zro";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b13")) << "23.3.2: the port one_zro connects b13";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b13 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b13")) << "23.3.2: b13 is bound to its declaration";
  }
  {
    // b14 (to one_not)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(14);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 14 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 14 has no port";
    EXPECT_EQ(low->getName(), std::string_view("one_not")) << "23.3.2.1: position 14 is the port one_not";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b14")) << "23.3.2: the port one_not connects b14";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b14 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b14")) << "23.3.2: b14 is bound to its declaration";
  }
  {
    // b15 (to one_buf)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(15);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 15 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 15 has no port";
    EXPECT_EQ(low->getName(), std::string_view("one_buf")) << "23.3.2.1: position 15 is the port one_buf";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b15")) << "23.3.2: the port one_buf connects b15";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b15 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b15")) << "23.3.2: b15 is bound to its declaration";
  }
  {
    // b16 (to one_one)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(16);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 16 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 16 has no port";
    EXPECT_EQ(low->getName(), std::string_view("one_one")) << "23.3.2.1: position 16 is the port one_one";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b16")) << "23.3.2: the port one_one connects b16";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b16 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b16")) << "23.3.2: b16 is bound to its declaration";
  }
  {
    // b17 (to magic_inverter)
    const hldb::NamedArgument *const argument = instance->getArguments()->at(17);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 17 is by position";
    const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << "23.3.2.1: connection 17 has no port";
    EXPECT_EQ(low->getName(), std::string_view("magic_inverter")) << "23.3.2.1: position 17 is the port magic_inverter";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b17")) << "23.3.2: the port magic_inverter connects b17";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b17 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b17")) << "23.3.2: b17 is bound to its declaration";
  }
}

// 9.2.1, 9.2.2: testbench.v lines 4-15 and 20-23 -- the procedures of testbench, with their statements.
TEST_F(YosysTestsIssue00628Test, TestbenchProcedures) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: testbench has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin $dumpfile(\"testbench.vcd\"); $dumpvars(0, testbench); #0 clk = 0; repeat (10000) begi"
      "n #5 clk = 1; #5 clk = 0; end $display(\"OKAY\"); end",
      "always @(posedge clk) begin i = (i + 1); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of testbench, each with its statements";
}

// 23.3.2.2: testbench.v line 28, 'assert_Z b1_test(.clk(clk), .A(b1));'
TEST_F(YosysTestsIssue00628Test, TestbenchCheckerB1) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("b1_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'b1_test' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: b1_test names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("assert_Z"))
      << "23.3.2: b1_test is an instance of assert_Z";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'b1_test' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_Z is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("assert_Z")) << "23.3.2: b1_test is bound to assert_Z";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: b1_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by name";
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
    // .A(b1)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b1")) << "23.3.2: the port A connects b1";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b1 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b1")) << "23.3.2: b1 is bound to its declaration";
  }
}

// 23.3.2.2: testbench.v line 30, 'assert_Z b17_test(.clk(clk), .A(b17));'
TEST_F(YosysTestsIssue00628Test, TestbenchCheckerB17) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("b17_test", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'b17_test' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: b17_test names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("assert_Z"))
      << "23.3.2: b17_test is an instance of assert_Z";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'b17_test' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module assert_Z is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("assert_Z")) << "23.3.2: b17_test is bound to assert_Z";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: b17_test has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 2u) << "23.3.2: 2 connections by name";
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
    // .A(b17)
    const hldb::NamedArgument *const argument = getArgument(instance, "A");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port A";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .A is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("b17")) << "23.3.2: the port A connects b17";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: b17 is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("b17")) << "23.3.2: b17 is bound to its declaration";
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsIssue00628Test, CheckerModules) {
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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
