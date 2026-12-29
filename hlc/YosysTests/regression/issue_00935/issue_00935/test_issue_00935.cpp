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

// Tests for tests/YosysTests/regression/issue_00935
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the PicoRV32 RISC-V core.
// Source under test: tests/YosysTests/regression/issue_00935/top.v (2979 lines); the lines checked are quoted
// with each test.
// (The original flow prepares picorv32 from top.v and writes it as SMT2; top.v is compiled alone here.)
// Checked:
//   - 23.2: the modules of top.v
//   - 6.20.2, 6.20.4: the parameters and some local parameters of picorv32
//   - 23.2.2.2, 22.6: the ports of picorv32, without the RISCV_FORMAL ones
//   - 23.2.2.2, 7.4, 9.2.2, 10.3.2: the ports, register array, procedure and assignments of picorv32_regs
//   - 22.5.1, 13.3: the `assert lines of picorv32 expand to calls of the task empty_statement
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
#include <hldb/parameter.h>
#include <hldb/part_select.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/repeat.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsIssue00935Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00935.hlc"}); }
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

// 23.2: top.v defines the picorv32 core and its co-processor and bus modules.
TEST_F(YosysTestsIssue00935Test, AllModulesAreDefined) {
  for (std::string_view name : {"picorv32", "picorv32_regs", "picorv32_pcpi_mul", "picorv32_pcpi_fast_mul",
                                "picorv32_pcpi_div", "picorv32_axi", "picorv32_axi_adapter", "picorv32_wb"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 6.20.2: top.v lines 58-78 -- the one-bit parameters of the parameter port list.
TEST_F(YosysTestsIssue00935Test, Picorv32Parameters) {
  const hldb::Module *const module = getModule("picorv32");
  ASSERT_NE(module, nullptr) << "module 'picorv32' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"ENABLE_COUNTERS", "1"},   {"ENABLE_COUNTERS64", "1"}, {"ENABLE_REGS_16_31", "1"}, {"ENABLE_REGS_DUALPORT", "1"},
      {"LATCHED_MEM_RDATA", "0"}, {"TWO_STAGE_SHIFT", "1"},   {"BARREL_SHIFTER", "0"},    {"TWO_CYCLE_COMPARE", "0"},
      {"TWO_CYCLE_ALU", "0"},     {"COMPRESSED_ISA", "0"},    {"CATCH_MISALIGN", "1"},    {"CATCH_ILLINSN", "1"},
      {"ENABLE_PCPI", "0"},       {"ENABLE_MUL", "0"},        {"ENABLE_FAST_MUL", "0"},   {"ENABLE_DIV", "0"},
      {"ENABLE_IRQ", "0"},        {"ENABLE_IRQ_QREGS", "1"},  {"ENABLE_IRQ_TIMER", "1"},  {"ENABLE_TRACE", "0"},
      {"REGS_INIT_ZERO", "0"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 6.20.4: top.v lines 145-147, 'localparam integer irq_timer = 0;' .. 'irq_buserror = 2;'
TEST_F(YosysTestsIssue00935Test, Picorv32LocalParameters) {
  const hldb::Module *const module = getModule("picorv32");
  ASSERT_NE(module, nullptr) << "module 'picorv32' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"irq_timer", "0"},
      {"irq_ebreak", "1"},
      {"irq_buserror", "2"},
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

// 23.2.2.2, 22.6: top.v lines 84-144 -- RISCV_FORMAL is not defined, so the rvfi_ ports are not
// part of the list.
TEST_F(YosysTestsIssue00935Test, Picorv32Ports) {
  const hldb::Module *const module = getModule("picorv32");
  ASSERT_NE(module, nullptr) << "module 'picorv32' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},          {"resetn", vpiInput},        {"trap", vpiOutput},         {"mem_valid", vpiOutput},
      {"mem_instr", vpiOutput},   {"mem_ready", vpiInput},     {"mem_addr", vpiOutput},     {"mem_wdata", vpiOutput},
      {"mem_wstrb", vpiOutput},   {"mem_rdata", vpiInput},     {"mem_la_read", vpiOutput},  {"mem_la_write", vpiOutput},
      {"mem_la_addr", vpiOutput}, {"mem_la_wdata", vpiOutput}, {"mem_la_wstrb", vpiOutput}, {"pcpi_valid", vpiOutput},
      {"pcpi_insn", vpiOutput},   {"pcpi_rs1", vpiOutput},     {"pcpi_rs2", vpiOutput},     {"pcpi_wr", vpiInput},
      {"pcpi_rd", vpiInput},      {"pcpi_wait", vpiInput},     {"pcpi_ready", vpiInput},    {"irq", vpiInput},
      {"eoi", vpiOutput},         {"trace_valid", vpiOutput},  {"trace_data", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 27u) << "23.2.2: 27 ports";
  for (size_t i = 0; i < 27u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.2.2.2: top.v lines 2104-2112, the ports of picorv32_regs.
TEST_F(YosysTestsIssue00935Test, RegsPorts) {
  const hldb::Module *const module = getModule("picorv32_regs");
  ASSERT_NE(module, nullptr) << "module 'picorv32_regs' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},    {"wen", vpiInput},   {"waddr", vpiInput},   {"raddr1", vpiInput},
      {"raddr2", vpiInput}, {"wdata", vpiInput}, {"rdata1", vpiOutput}, {"rdata2", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 8u) << "23.2.2: 8 ports";
  for (size_t i = 0; i < 8u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 7.4: top.v line 2113, 'reg [31:0] regs [0:30];'
TEST_F(YosysTestsIssue00935Test, RegsArray) {
  const hldb::Module *const module = getModule("picorv32_regs");
  ASSERT_NE(module, nullptr) << "23.2: module 'picorv32_regs' not found";
  const hldb::Variable *const array = hldb::findByName<hldb::Variable>("regs", module->getVariables());
  ASSERT_NE(array, nullptr) << "7.4: the array regs is not declared";
  const hldb::ArrayTypespec *const type = hldb::getTypespec<hldb::ArrayTypespec>(array);
  ASSERT_NE(type, nullptr) << "7.4: regs is an unpacked array";
  ASSERT_NE(type->getRange(), nullptr) << "7.4: regs has no unpacked dimension";
  EXPECT_EQ(text(type->getRange()->getLeftExpr()), std::string_view("0")) << "7.4: the dimension [0:30]";
  EXPECT_EQ(text(type->getRange()->getRightExpr()), std::string_view("30")) << "7.4: the dimension [0:30]";
  const hldb::Typespec *const element = hldb::getTypespec(type->getElemTypespec());
  ASSERT_NE(element, nullptr) << "7.4: regs has no element type";
  EXPECT_EQ(hldb::getBitWidth(element).value_or(0), 32u) << "7.4: each element of regs is 32 bits wide";
}

// 9.2.2: top.v lines 2115-2116, 'always @(posedge clk) if (wen) regs[~waddr[4:0]] <= wdata;'
TEST_F(YosysTestsIssue00935Test, RegsProcedure) {
  const hldb::Module *const module = getModule("picorv32_regs");
  ASSERT_NE(module, nullptr) << "23.2: module 'picorv32_regs' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: picorv32_regs has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "always @(posedge clk) if (wen) regs[~waddr[4:0]] <= wdata;",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of picorv32_regs, each with its statements";
}

// 10.3.2: top.v lines 2118-2119, 'assign rdata1 = regs[~raddr1[4:0]];', 'assign rdata2 =
// regs[~raddr2[4:0]];'
TEST_F(YosysTestsIssue00935Test, RegsContinuousAssignments) {
  const hldb::Module *const module = getModule("picorv32_regs");
  ASSERT_NE(module, nullptr) << "23.2: module 'picorv32_regs' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: picorv32_regs has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "rdata1 = regs[~raddr1[4:0]]",
      "rdata2 = regs[~raddr2[4:0]]",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of picorv32_regs, each 'target = value'";
}

// 22.5.1, 13.3: top.v lines 42, 198-202 and 533-615 -- FORMAL is not defined, so '`define
// assert(assert_expr) empty_statement' is in force and each of the 13 '`assert(...);' lines in picorv32 is
// the call 'empty_statement;' of the task declared in picorv32.
TEST_F(YosysTestsIssue00935Test, Picorv32AssertMacroCallsTask) {
  const hldb::Module *const module = getModule("picorv32");
  ASSERT_NE(module, nullptr) << "23.2: module 'picorv32' not found";
  const hldb::Task *const task = hldb::findByName<hldb::Task>("empty_statement", module->getTaskFuncs());
  ASSERT_NE(task, nullptr) << "13.3: the task empty_statement is declared in picorv32";
  size_t calls = 0;
  for (const hldb::Any *const object : m_session->getDatabase().getObjects()) {
    const hldb::TaskCall *const call = any_cast<hldb::TaskCall>(object);
    if ((call == nullptr) || (call->getName() != std::string_view("empty_statement"))) continue;
    const hldb::Any *owner = call->getParent();
    while ((owner != nullptr) && (owner->getAnyType() != hldb::AnyType::Module)) owner = owner->getParent();
    if (owner != module) continue;
    ++calls;
    EXPECT_EQ(call->getTaskFunc(), task) << "13.3: 'empty_statement;' calls the task of picorv32";
  }
  EXPECT_EQ(calls, 13u) << "22.5.1: the 13 `assert lines expand to calls of empty_statement";
}

// The design is legal: top.v compiles without errors. (The macros debug and assert are
// defined with an argument their body does not use; HLC's warnings about that are advisory
// and not checked.)
TEST_F(YosysTestsIssue00935Test, CompilesWithoutErrors) {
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
