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

// Tests for tests/YosysTests/regression/issue_00896
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a memory with a registered read address, and a testbench that compares it with its netlist.
// Source under test: tests/YosysTests/regression/common.v (59 lines),
// tests/YosysTests/regression/issue_00896/testbench.v (45 lines),
// tests/YosysTests/regression/issue_00896/outreg.v (21 lines); the lines checked are quoted with each test.
// (The original flow synthesizes outreg.v, renames the result dut_syn, and simulates it with testbench.v,
// which includes "../outreg.v" from a work directory, with common.v. common.v and testbench.v are compiled
// here with that work directory, issue_00896/work_issue_00896, on the include path; the directory is not in
// the tree, so the include is found only because '<dir>/../outreg.v' is resolved as text to
// issue_00896/outreg.v, and HLC's warning that the include directory does not exist is not checked. The
// synthesized dut_syn is not in the tree either, and HLC's report that it is not defined is not checked.)
// Checked:
//   - 23.2.2.2, 6.7, 6.8: the ports and declarations of dut
//   - 7.4: the memory mem
//   - 9.2.2, 10.3.2: the procedures and the continuous assignment of dut
//   - 6.7, 6.8: the declarations and initializers of tb
//   - 22.4, 23.3.2.2: dut_i, from the included outreg.v, and dut_syn_i as written
//   - 9.2.1, 9.2.2: the procedures of tb, with their statements
//   - common.v: the checker modules assert_dff, assert_tri, assert_Z, assert_X, assert_comb take inputs and hold
//     one always procedure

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

class YosysTestsIssue00896Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00896.hlc"}); }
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

// 23.2.2.2: outreg.v lines 1-7, 'module dut( input fast_clk, slow_clk, input [3:0] waddr, raddr,
// input [3:0] wdata, input wen, output [3:0] rdata );'
TEST_F(YosysTestsIssue00896Test, DutPorts) {
  const hldb::Module *const module = getModule("dut");
  ASSERT_NE(module, nullptr) << "module 'dut' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"fast_clk", vpiInput}, {"slow_clk", vpiInput}, {"waddr", vpiInput},  {"raddr", vpiInput},
      {"wdata", vpiInput},    {"wen", vpiInput},      {"rdata", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 7u) << "23.2.2: 7 ports";
  for (size_t i = 0; i < 7u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: outreg.v lines 2-10 -- the ports are wires; 'reg [3:0] raddr_reg;'
TEST_F(YosysTestsIssue00896Test, DutDeclarations) {
  const hldb::Module *const module = getModule("dut");
  ASSERT_NE(module, nullptr) << "module 'dut' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("fast_clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'fast_clk' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: fast_clk is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: fast_clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("fast_clk", module->getVariables()), nullptr)
        << "6.5: fast_clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("slow_clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'slow_clk' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: slow_clk is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: slow_clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("slow_clk", module->getVariables()), nullptr)
        << "6.5: slow_clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("waddr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'waddr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: waddr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: waddr is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("waddr", module->getVariables()), nullptr)
        << "6.5: waddr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("raddr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'raddr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: raddr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: raddr is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("raddr", module->getVariables()), nullptr)
        << "6.5: raddr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("wdata", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'wdata' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: wdata is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: wdata is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("wdata", module->getVariables()), nullptr)
        << "6.5: wdata is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("wen", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'wen' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: wen is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: wen is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("wen", module->getVariables()), nullptr)
        << "6.5: wen is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rdata", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rdata' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: rdata is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: rdata is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rdata", module->getVariables()), nullptr)
        << "6.5: rdata is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("raddr_reg", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'raddr_reg' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: raddr_reg is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("raddr_reg", module->getNets()), nullptr)
        << "6.5: raddr_reg is a variable, not a net";
  }
}

// 7.4: outreg.v line 9, 'reg [3:0] mem[0:15];'
TEST_F(YosysTestsIssue00896Test, DutMemory) {
  const hldb::Module *const module = getModule("dut");
  ASSERT_NE(module, nullptr) << "23.2: module 'dut' not found";
  const hldb::Variable *const array = hldb::findByName<hldb::Variable>("mem", module->getVariables());
  ASSERT_NE(array, nullptr) << "7.4: the array mem is not declared";
  const hldb::ArrayTypespec *const type = hldb::getTypespec<hldb::ArrayTypespec>(array);
  ASSERT_NE(type, nullptr) << "7.4: mem is an unpacked array";
  ASSERT_NE(type->getRange(), nullptr) << "7.4: mem has no unpacked dimension";
  EXPECT_EQ(text(type->getRange()->getLeftExpr()), std::string_view("0")) << "7.4: the dimension [0:15]";
  EXPECT_EQ(text(type->getRange()->getRightExpr()), std::string_view("15")) << "7.4: the dimension [0:15]";
  const hldb::Typespec *const element = hldb::getTypespec(type->getElemTypespec());
  ASSERT_NE(element, nullptr) << "7.4: mem has no element type";
  EXPECT_EQ(hldb::getBitWidth(element).value_or(0), 4u) << "7.4: each element of mem is 4 bits wide";
}

// 9.2.2: outreg.v lines 12-18 -- the write and the registered read address.
TEST_F(YosysTestsIssue00896Test, DutProcedures) {
  const hldb::Module *const module = getModule("dut");
  ASSERT_NE(module, nullptr) << "23.2: module 'dut' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: dut has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge fast_clk) begin if (wen) mem[waddr] <= wdata; end",
      "always @(posedge slow_clk) raddr_reg <= raddr;",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of dut, each with its statements";
}

// 10.3.2, 7.4.6: outreg.v line 20, 'assign rdata = mem[raddr_reg];'
TEST_F(YosysTestsIssue00896Test, DutContinuousAssignment) {
  const hldb::Module *const module = getModule("dut");
  ASSERT_NE(module, nullptr) << "23.2: module 'dut' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: dut has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "rdata = mem[raddr_reg]",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of dut, each 'target = value'";
}

// 6.7, 6.8: testbench.v lines 4-27 -- the variables of tb and 'wire [3:0] rdata, rdata_postsyn;'
TEST_F(YosysTestsIssue00896Test, TbDeclarations) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "module 'tb' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rdata", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rdata' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: rdata is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: rdata is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rdata", module->getVariables()), nullptr)
        << "6.5: rdata is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("rdata_postsyn", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'rdata_postsyn' not found";
    EXPECT_EQ(net->getNetType(), vpiWire)
        << "6.7, 22.8: rdata_postsyn is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 4u) << "6.9.1: rdata_postsyn is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("rdata_postsyn", module->getVariables()), nullptr)
        << "6.5: rdata_postsyn is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("fast_clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'fast_clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: fast_clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("fast_clk", module->getNets()), nullptr)
        << "6.5: fast_clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("slow_clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'slow_clk' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: slow_clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("slow_clk", module->getNets()), nullptr)
        << "6.5: slow_clk is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("wdata", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'wdata' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: wdata is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("wdata", module->getNets()), nullptr)
        << "6.5: wdata is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("waddr", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'waddr' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: waddr is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("waddr", module->getNets()), nullptr)
        << "6.5: waddr is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("raddr", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'raddr' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 4u) << "6.9.1: raddr is 4 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("raddr", module->getNets()), nullptr)
        << "6.5: raddr is a variable, not a net";
  }
}

// 6.8: testbench.v lines 4, 17, 20 and 23 -- 'reg [7:0] wdata = 1;', 'reg [3:0] waddr = 0;',
// 'reg [3:0] raddr = 0;'; the clocks have no initializer.
TEST_F(YosysTestsIssue00896Test, TbInitializers) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "23.2: module 'tb' not found";
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("wdata", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'wdata' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: wdata has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("1")) << "6.8: wdata is initialized to 1";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("waddr", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'waddr' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: waddr has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: waddr is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("raddr", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'raddr' not found";
    const hldb::Constant *const init = variable->getExpr<hldb::Constant>();
    ASSERT_NE(init, nullptr) << "6.8: raddr has an initializer";
    EXPECT_EQ(init->getDecompile(), std::string_view("0")) << "6.8: raddr is initialized to 0";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("fast_clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'fast_clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: fast_clk is declared without an initializer";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("slow_clk", module->getVariables());
    ASSERT_NE(variable, nullptr) << "6.8: variable 'slow_clk' not found";
    EXPECT_EQ(variable->getExpr(), nullptr) << "6.8: slow_clk is declared without an initializer";
  }
}

// 23.3.2.2, 22.4: testbench.v lines 1 and 29-33 -- dut comes from outreg.v, which testbench.v
// includes.
TEST_F(YosysTestsIssue00896Test, TbDut) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "23.2: module 'tb' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("dut_i", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'dut_i' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: dut_i names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("dut"))
      << "23.3.2: dut_i is an instance of dut";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'dut_i' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module dut is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("dut")) << "23.3.2: dut_i is bound to dut";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: dut_i has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 7u) << "23.3.2: 7 connections by name";
  {
    // .fast_clk(fast_clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "fast_clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port fast_clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .fast_clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("fast_clk"))
        << "23.3.2: the port fast_clk connects fast_clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: fast_clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("fast_clk")) << "23.3.2: fast_clk is bound to its declaration";
  }
  {
    // .slow_clk(slow_clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "slow_clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port slow_clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .slow_clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("slow_clk"))
        << "23.3.2: the port slow_clk connects slow_clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: slow_clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("slow_clk")) << "23.3.2: slow_clk is bound to its declaration";
  }
  {
    // .raddr(raddr)
    const hldb::NamedArgument *const argument = getArgument(instance, "raddr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port raddr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .raddr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("raddr")) << "23.3.2: the port raddr connects raddr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: raddr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("raddr")) << "23.3.2: raddr is bound to its declaration";
  }
  {
    // .waddr(waddr)
    const hldb::NamedArgument *const argument = getArgument(instance, "waddr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port waddr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .waddr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("waddr")) << "23.3.2: the port waddr connects waddr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: waddr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("waddr")) << "23.3.2: waddr is bound to its declaration";
  }
  {
    // .wen(1'b1)
    const hldb::NamedArgument *const argument = getArgument(instance, "wen");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port wen";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .wen is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("1'b1")) << "23.3.2: the port wen connects 1'b1";
  }
  {
    // .wdata(wdata[3:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "wdata");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port wdata";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .wdata is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("wdata[3:0]"))
        << "23.3.2: the port wdata connects wdata[3:0]";
  }
  {
    // .rdata(rdata)
    const hldb::NamedArgument *const argument = getArgument(instance, "rdata");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port rdata";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rdata is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("rdata")) << "23.3.2: the port rdata connects rdata";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: rdata is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("rdata")) << "23.3.2: rdata is bound to its declaration";
  }
}

// 23.3.2.2: testbench.v lines 35-39 -- dut_syn is the netlist the flow synthesizes, which is not
// compiled here; the instance is checked as written.
TEST_F(YosysTestsIssue00896Test, TbSynthesizedDut) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "23.2: module 'tb' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("dut_syn_i", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'dut_syn_i' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: dut_syn_i names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("dut_syn"))
      << "23.3.2: dut_syn_i is an instance of dut_syn";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: dut_syn_i has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 7u) << "23.3.2: 7 connections by name";
  {
    // .fast_clk(fast_clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "fast_clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port fast_clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .fast_clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("fast_clk"))
        << "23.3.2: the port fast_clk connects fast_clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: fast_clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("fast_clk")) << "23.3.2: fast_clk is bound to its declaration";
  }
  {
    // .slow_clk(slow_clk)
    const hldb::NamedArgument *const argument = getArgument(instance, "slow_clk");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port slow_clk";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .slow_clk is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("slow_clk"))
        << "23.3.2: the port slow_clk connects slow_clk";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: slow_clk is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("slow_clk")) << "23.3.2: slow_clk is bound to its declaration";
  }
  {
    // .raddr(raddr)
    const hldb::NamedArgument *const argument = getArgument(instance, "raddr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port raddr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .raddr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("raddr")) << "23.3.2: the port raddr connects raddr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: raddr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("raddr")) << "23.3.2: raddr is bound to its declaration";
  }
  {
    // .waddr(waddr)
    const hldb::NamedArgument *const argument = getArgument(instance, "waddr");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port waddr";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .waddr is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("waddr")) << "23.3.2: the port waddr connects waddr";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: waddr is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("waddr")) << "23.3.2: waddr is bound to its declaration";
  }
  {
    // .wen(1'b1)
    const hldb::NamedArgument *const argument = getArgument(instance, "wen");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port wen";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .wen is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("1'b1")) << "23.3.2: the port wen connects 1'b1";
  }
  {
    // .wdata(wdata[3:0])
    const hldb::NamedArgument *const argument = getArgument(instance, "wdata");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port wdata";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .wdata is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("wdata[3:0]"))
        << "23.3.2: the port wdata connects wdata[3:0]";
  }
  {
    // .rdata(rdata_postsyn)
    const hldb::NamedArgument *const argument = getArgument(instance, "rdata");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port rdata";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .rdata is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("rdata_postsyn"))
        << "23.3.2: the port rdata connects rdata_postsyn";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: rdata_postsyn is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("rdata_postsyn"))
        << "23.3.2: rdata_postsyn is bound to its declaration";
  }
}

// 9.2.1, 9.2.2, 9.4: testbench.v lines 6-24 and 40-44 -- the procedures of tb, with their statements;
// 'repeat (80) @(posedge slow_clk);' waits on an event control with no statement.
TEST_F(YosysTestsIssue00896Test, TbProcedures) {
  const hldb::Module *const module = getModule("tb");
  ASSERT_NE(module, nullptr) << "23.2: module 'tb' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: tb has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin $dumpfile(\"testbench.vcd\"); $dumpvars(0, tb); repeat (80) @(posedge slow_clk); $disp"
      "lay(\"OKAY\"); $finish; end",
      "always #4 fast_clk = (fast_clk === 1'b0);",
      "always #12 slow_clk = (slow_clk === 1'b0);",
      "always @(posedge fast_clk) wdata <= {wdata[6:0],(wdata[7] ^ wdata[2])};",
      "always @(posedge fast_clk) waddr <= (waddr + 1'b1);",
      "always @(posedge slow_clk) raddr <= (raddr + 1'b1);",
      "always @(posedge fast_clk) if (rdata_postsyn != rdata) begin $display(\"ERROR\"); $finish; end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of tb, each with its statements";
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always
// procedure.
TEST_F(YosysTestsIssue00896Test, CheckerModules) {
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
