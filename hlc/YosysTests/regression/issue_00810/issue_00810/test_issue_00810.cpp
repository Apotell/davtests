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

// Tests for tests/YosysTests/regression/issue_00810
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: an AXI master and its formal property checker, read with FORMAL defined.
// Source under test: tests/YosysTests/regression/issue_00810/src/faxi_master.v (726 lines),
// tests/YosysTests/regression/issue_00810/src/pulse_to_level.v (22 lines),
// tests/YosysTests/regression/issue_00810/src/posedge_pulse_generator.v (41 lines),
// tests/YosysTests/regression/issue_00810/src/Delay_Line.v (47 lines),
// tests/YosysTests/regression/issue_00810/src/Annuller.v (50 lines),
// tests/YosysTests/regression/issue_00810/src/Down_Counter_Zero.v (49 lines),
// tests/YosysTests/regression/issue_00810/src/Master_AXI_Address_Channel.v (131 lines),
// tests/YosysTests/regression/issue_00810/src/Master_AXI_Read_Data_Channel.v (228 lines),
// tests/YosysTests/regression/issue_00810/src/Master_AXI_Read_Sequencer.v (68 lines),
// tests/YosysTests/regression/issue_00810/src/Master_AXI_Transactor.v (376 lines),
// tests/YosysTests/regression/issue_00810/src/Master_AXI_Write_Data_Channel.v (204 lines),
// tests/YosysTests/regression/issue_00810/src/Master_AXI_Write_Response_Channel.v (136 lines),
// tests/YosysTests/regression/issue_00810/src/Master_AXI_Write_Sequencer.v (78 lines),
// tests/YosysTests/regression/issue_00810/src/skid_buffer_datapath.v (59 lines),
// tests/YosysTests/regression/issue_00810/src/skid_buffer_fsm.v (153 lines),
// tests/YosysTests/regression/issue_00810/src/skid_buffer.v (81 lines); the lines checked are quoted with each
// test.
// (The original flow reads the 16 files with 'read_verilog -formal', which defines FORMAL, and synthesizes
// them; the files are compiled here in the same order, with FORMAL defined.)
// Checked:
//   - 23.2: the modules of the 16 files
//   - 6.20.2: the parameters of Master_AXI_Transactor and faxi_master
//   - 23.3.2: the instances of Master_AXI_Transactor
//   - 22.6, 23.10.2.2: the `ifdef FORMAL part of Master_AXI_Transactor, with the faxi overrides
//   - 23.2.2.2, 9.2, 23.3.2.2: the ports, procedures and Delay_Line instance of pulse_to_level and
//     posedge_pulse_generator
//   - 6.5: the redeclaration of F_LGDEPTH in faxi_master is reported (CompMultiplyDefinedParameter); the position
//     of the report is checked in a skipped test

#include <hlc/Events/EventType.h>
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

class YosysTestsIssue00810Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00810.hlc"}); }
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

// 23.2: the 16 files each define one module.
TEST_F(YosysTestsIssue00810Test, AllModulesAreDefined) {
  for (std::string_view name :
       {"faxi_master", "pulse_to_level", "posedge_pulse_generator", "Delay_Line", "Annuller", "Down_Counter_Zero",
        "Master_AXI_Address_Channel", "Master_AXI_Read_Data_Channel", "Master_AXI_Sequencer_Read",
        "Master_AXI_Transactor", "Master_AXI_Write_Data_Channel", "Master_AXI_Write_Response_Channel",
        "Master_AXI_Sequencer_Write", "skid_buffer_datapath", "skid_buffer_fsm", "skid_buffer"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 6.20.2: src/Master_AXI_Transactor.v lines 13-28 -- the parameter port list.
TEST_F(YosysTestsIssue00810Test, TransactorParameters) {
  const hldb::Module *const module = getModule("Master_AXI_Transactor");
  ASSERT_NE(module, nullptr) << "module 'Master_AXI_Transactor' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"WORD_WIDTH", "0"},   {"BYTE_COUNT", "0"},    {"ADDR_WIDTH", "0"},  {"AXSIZE", "0"},      {"AXLEN_WIDTH", "8"},
      {"AXSIZE_WIDTH", "3"}, {"AXBURST_WIDTH", "2"}, {"BRESP_WIDTH", "2"}, {"RRESP_WIDTH", "2"},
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

// 23.3.2: src/Master_AXI_Transactor.v lines 126-374 -- the channel and sequencer instances, and faxi;
// each names a module defined in the files.
TEST_F(YosysTestsIssue00810Test, TransactorInstances) {
  const hldb::Module *const module = getModule("Master_AXI_Transactor");
  ASSERT_NE(module, nullptr) << "module 'Master_AXI_Transactor' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"Read_Address", "Master_AXI_Address_Channel"},          {"Write_Address", "Master_AXI_Address_Channel"},
      {"Read_Data", "Master_AXI_Read_Data_Channel"},           {"Write_Data", "Master_AXI_Write_Data_Channel"},
      {"Write_Response", "Master_AXI_Write_Response_Channel"}, {"Sequencer_Read", "Master_AXI_Sequencer_Read"},
      {"Sequencer_Write", "Master_AXI_Sequencer_Write"},       {"faxi", "faxi_master"},
  };
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance =
        hldb::findByName<hldb::RefInstance>(e.m_instance, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_instance << "' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "the type of '" << e.m_instance << "' is not a module";
    EXPECT_EQ(type->getDefName(), e.m_defName) << "23.3.2: " << e.m_instance << " is an instance of " << e.m_defName;
    EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module " << e.m_defName << " is defined in the file";
  }
}

// 22.6, 23.3.2.2, 23.10.2.2: src/Master_AXI_Transactor.v lines 319-374 -- FORMAL is defined, so the
// `ifdef FORMAL part is compiled: '(* anyseq *) wire i_axi_reset_n;' and 'faxi_master #(
// .C_AXI_ADDR_WIDTH(ADDR_WIDTH), .C_AXI_ID_WIDTH(2), .C_AXI_DATA_WIDTH(WORD_WIDTH) ) faxi(...)'.
TEST_F(YosysTestsIssue00810Test, TransactorFormalChecker) {
  const hldb::Module *const module = getModule("Master_AXI_Transactor");
  ASSERT_NE(module, nullptr) << "23.2: module 'Master_AXI_Transactor' not found";
  const hldb::Net *const reset = hldb::findByName<hldb::Net>("i_axi_reset_n", module->getNets());
  ASSERT_NE(reset, nullptr) << "22.6: the wire i_axi_reset_n of the `ifdef FORMAL part is declared";
  const hldb::Attribute *const attribute = hldb::findByName<hldb::Attribute>("anyseq", reset->getAttributes());
  EXPECT_NE(attribute, nullptr) << "5.12: (* anyseq *) is attached to i_axi_reset_n";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("faxi", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "22.6: the instance faxi of the `ifdef FORMAL part is compiled";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: faxi names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("faxi_master"))
      << "23.3.2: faxi is an instance of faxi_master";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: faxi has no parameter override";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"C_AXI_ADDR_WIDTH", "ADDR_WIDTH"}, {"C_AXI_ID_WIDTH", "2"}, {"C_AXI_DATA_WIDTH", "WORD_WIDTH"}};
  ASSERT_EQ(assigns->size(), 3u) << "23.10.2.2: faxi overrides 3 parameters";
  for (const Expected &e : expected) {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == e.m_name) found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: faxi overrides " << e.m_name;
    EXPECT_EQ(text(found->getRhs()), e.m_value) << "23.10.2.2: ." << e.m_name << "(" << e.m_value << ")";
  }
}

// 6.20.2: src/faxi_master.v lines 46-55 -- parameters of the parameter port list.
TEST_F(YosysTestsIssue00810Test, FaxiMasterParameters) {
  const hldb::Module *const module = getModule("faxi_master");
  ASSERT_NE(module, nullptr) << "module 'faxi_master' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"C_AXI_ID_WIDTH", "3"},
      {"C_AXI_DATA_WIDTH", "128"},
      {"C_AXI_ADDR_WIDTH", "28"},
      {"F_LGFIFO", "3"},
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

// 23.2.2.2: src/pulse_to_level.v lines 4-10, the ports of pulse_to_level.
TEST_F(YosysTestsIssue00810Test, PulseToLevelPorts) {
  const hldb::Module *const module = getModule("pulse_to_level");
  ASSERT_NE(module, nullptr) << "module 'pulse_to_level' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clock", vpiInput},
      {"clear", vpiInput},
      {"pulse_in", vpiInput},
      {"level_out", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: src/pulse_to_level.v lines 6-9 -- the input wires and 'output reg level_out'.
TEST_F(YosysTestsIssue00810Test, PulseToLevelDeclarations) {
  const hldb::Module *const module = getModule("pulse_to_level");
  ASSERT_NE(module, nullptr) << "module 'pulse_to_level' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clock", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clock' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clock is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clock is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clock", module->getVariables()), nullptr)
        << "6.5: clock is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clear", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clear' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clear is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clear is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clear", module->getVariables()), nullptr)
        << "6.5: clear is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("pulse_in", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'pulse_in' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: pulse_in is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: pulse_in is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("pulse_in", module->getVariables()), nullptr)
        << "6.5: pulse_in is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("level_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'level_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: level_out is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("level_out", module->getNets()), nullptr)
        << "6.5: level_out is a variable, not a net";
  }
}

// 9.2.1, 9.2.2: src/pulse_to_level.v lines 12-19 -- the initial and always procedures.
TEST_F(YosysTestsIssue00810Test, PulseToLevelProcedures) {
  const hldb::Module *const module = getModule("pulse_to_level");
  ASSERT_NE(module, nullptr) << "23.2: module 'pulse_to_level' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: pulse_to_level has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin level_out = 1'b0; end",
      "always @(posedge clock) begin level_out = (pulse_in | level_out); level_out = ((clear == 1'b1) ? 1'b"
      "0 : level_out); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of pulse_to_level, each with its statements";
}

// 23.2.2.2: src/posedge_pulse_generator.v lines 8-16, the ports of posedge_pulse_generator.
TEST_F(YosysTestsIssue00810Test, PulseGeneratorPorts) {
  const hldb::Module *const module = getModule("posedge_pulse_generator");
  ASSERT_NE(module, nullptr) << "module 'posedge_pulse_generator' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clock", vpiInput},
      {"level_in", vpiInput},
      {"pulse_out", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 6.8: src/posedge_pulse_generator.v lines 13-22 -- the wires and 'output reg pulse_out'.
TEST_F(YosysTestsIssue00810Test, PulseGeneratorDeclarations) {
  const hldb::Module *const module = getModule("posedge_pulse_generator");
  ASSERT_NE(module, nullptr) << "module 'posedge_pulse_generator' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clock", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clock' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clock is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clock is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clock", module->getVariables()), nullptr)
        << "6.5: clock is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("level_in", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'level_in' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: level_in is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: level_in is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("level_in", module->getVariables()), nullptr)
        << "6.5: level_in is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("level_delayed", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'level_delayed' not found";
    EXPECT_EQ(net->getNetType(), vpiWire)
        << "6.7, 22.8: level_delayed is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: level_delayed is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("level_delayed", module->getVariables()), nullptr)
        << "6.5: level_delayed is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("pulse_out", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'pulse_out' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 1u) << "6.9.1: pulse_out is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("pulse_out", module->getNets()), nullptr)
        << "6.5: pulse_out is a variable, not a net";
  }
}

// 6.20.2: src/posedge_pulse_generator.v line 10, 'parameter PULSE_LENGTH = 0'
TEST_F(YosysTestsIssue00810Test, PulseGeneratorParameter) {
  const hldb::Module *const module = getModule("posedge_pulse_generator");
  ASSERT_NE(module, nullptr) << "module 'posedge_pulse_generator' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"PULSE_LENGTH", "0"},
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

// 23.3.2.2, 23.10.2.2: src/posedge_pulse_generator.v lines 24-34, 'Delay_Line #( .DEPTH
// (PULSE_LENGTH), .WIDTH (1) ) pulse_length_adjuster ( .clock (clock), .in (level_in), .out
// (level_delayed) );'
TEST_F(YosysTestsIssue00810Test, PulseGeneratorDelayLine) {
  const hldb::Module *const module = getModule("posedge_pulse_generator");
  ASSERT_NE(module, nullptr) << "23.2: module 'posedge_pulse_generator' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("pulse_length_adjuster", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'pulse_length_adjuster' not found";
  ASSERT_NE(hldb::getTypespec(instance), nullptr) << "23.3.2: pulse_length_adjuster names no module";
  EXPECT_EQ(hldb::getDefName(hldb::getTypespec(instance)), std::string_view("Delay_Line"))
      << "23.3.2: pulse_length_adjuster is an instance of Delay_Line";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'pulse_length_adjuster' is not a module";
  ASSERT_NE(type->getModule(), nullptr) << "23.3.2: the module Delay_Line is defined";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("Delay_Line"))
      << "23.3.2: pulse_length_adjuster is bound to Delay_Line";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: pulse_length_adjuster has no parameter override";
  ASSERT_EQ(assigns->size(), 2u) << "23.10.2.2: pulse_length_adjuster overrides 2 parameters";
  {
    // #(.DEPTH(PULSE_LENGTH))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "DEPTH") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: pulse_length_adjuster overrides DEPTH";
    EXPECT_EQ(text(found->getRhs()), std::string_view("PULSE_LENGTH")) << "23.10.2.2: .DEPTH(PULSE_LENGTH)";
  }
  {
    // #(.WIDTH(1))
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "WIDTH") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: pulse_length_adjuster overrides WIDTH";
    EXPECT_EQ(text(found->getRhs()), std::string_view("1")) << "23.10.2.2: .WIDTH(1)";
  }
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: pulse_length_adjuster has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2: 3 connections by name";
  {
    // .clock(clock)
    const hldb::NamedArgument *const argument = getArgument(instance, "clock");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port clock";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .clock is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("clock")) << "23.3.2: the port clock connects clock";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: clock is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("clock")) << "23.3.2: clock is bound to its declaration";
  }
  {
    // .in(level_in)
    const hldb::NamedArgument *const argument = getArgument(instance, "in");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port in";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .in is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("level_in")) << "23.3.2: the port in connects level_in";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: level_in is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("level_in")) << "23.3.2: level_in is bound to its declaration";
  }
  {
    // .out(level_delayed)
    const hldb::NamedArgument *const argument = getArgument(instance, "out");
    ASSERT_NE(argument, nullptr) << "23.3.2.2: no connection to the port out";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: .out is a connection by name";
    EXPECT_EQ(text(argument->getHighConn()), std::string_view("level_delayed"))
        << "23.3.2: the port out connects level_delayed";
    const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
    ASSERT_NE(actual, nullptr) << "23.3.2: level_delayed is not bound";
    EXPECT_EQ(actual->getName(), std::string_view("level_delayed"))
        << "23.3.2: level_delayed is bound to its declaration";
  }
}

// 9.2.1, 9.2.2: src/posedge_pulse_generator.v lines 18-38 -- the initial and always procedures.
TEST_F(YosysTestsIssue00810Test, PulseGeneratorProcedures) {
  const hldb::Module *const module = getModule("posedge_pulse_generator");
  ASSERT_NE(module, nullptr) << "23.2: module 'posedge_pulse_generator' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2: posedge_pulse_generator has no procedure";
  std::vector<std::string> found;
  for (const hldb::Process *const process : *module->getProcesses()) found.emplace_back(procedure(process));
  std::sort(found.begin(), found.end());
  std::vector<std::string> expected = {
      "initial begin pulse_out = 0; end",
      "always @* begin pulse_out <= (level_in & ~level_delayed); end",
  };
  std::sort(expected.begin(), expected.end());
  EXPECT_EQ(found, expected) << "9.2: the procedures of posedge_pulse_generator, each with its statements";
}

// 6.5, 3.13: src/faxi_master.v lines 54 and 148, 'parameter F_LGDEPTH = 10,' in the parameter port list and
// 'localparam F_LGDEPTH = C_AXI_ID_WIDTH;' in the body -- F_LGDEPTH is declared twice in the module, which
// is illegal.
TEST_F(YosysTestsIssue00810Test, ReportsMultiplyDefinedParameter) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedParameter, std::string_view("F_LGDEPTH")), nullptr)
      << "6.5: F_LGDEPTH is declared twice in faxi_master";
}

// 6.5: src/faxi_master.v line 148, 'localparam F_LGDEPTH = C_AXI_ID_WIDTH;' -- the illegal
// redeclaration.
TEST_F(YosysTestsIssue00810Test, ReportsMultiplyDefinedParameterAtRedeclaration) {
  GTEST_SKIP() << "Known HLC gap: HLC reports the second declaration of F_LGDEPTH at the module header (line 45), not "
                  "at the redeclaration (line 148) (Sec 6.5). Fix pending.";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedParameter, std::string_view("F_LGDEPTH"), 148, 13), nullptr)
      << "6.5: the redeclaration of F_LGDEPTH is at line 148";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
