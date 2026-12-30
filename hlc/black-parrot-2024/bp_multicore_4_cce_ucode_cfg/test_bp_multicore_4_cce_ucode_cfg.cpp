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

// Tests for tests/black-parrot-2024
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: BlackParrot in configuration e_bp_multicore_4_cce_ucode_cfg, compiled from
// bp_multicore_4_cce_ucode_cfg.f with top wrapper. Source under test:
// tests/black-parrot-2024/bp_multicore_4_cce_ucode_cfg.f and the files it lists; the lines checked are quoted with each
// test. Checked:
//   - 6.20.2, 6.19: the configuration parameter of wrapper and the enumeration constant it names
//   - 23.2.2.2: the ports of wrapper
//   - 23.3.2.4, 23.10.2.2: its instance of bp_processor, with the configuration passed down
//   - 26.2: the packages wrapper imports
//   - 27.5, 23.3.2: the modules named only in generate branches, and declared nowhere
//   - 23.3.2.3: the implicit port connections written by macros in bsg_launch_sync_sync

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/event_control.h>
#include <hldb/for_stmt.h>
#include <hldb/if_else.h>
#include <hldb/if_stmt.h>
#include <hldb/indexed_part_select.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/package.h>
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
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class BpMulticore4CceUcodeCfgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "bp_multicore_4_cce_ucode_cfg.hlc"}); }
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

  static const hldb::Package *getPackage(std::string_view name) {
    return hldb::findByDefName<hldb::Package>(name, m_design->getAllPackages());
  }
};

// 6.20.2, 23.2.1: wrappers/bp_multicore_4_cce_ucode_cfg.sv line 20, '#(parameter bp_params_e bp_params_p =
// e_bp_multicore_4_cce_ucode_cfg' -- the configuration is the enumeration constant of bp_common_pkg that the wrapper
// names by default.
TEST_F(BpMulticore4CceUcodeCfgTest, WrapperConfiguration) {
  const hldb::Module *const module = getModule("wrapper");
  ASSERT_NE(module, nullptr) << "23.2: module 'wrapper' not found";
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("bp_params_p", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "6.20.2: parameter 'bp_params_p' not found";
  EXPECT_FALSE(parameter->getLocalParam()) << "6.20.2: bp_params_p is a parameter";
  EXPECT_EQ(text(parameter->getExpr()), std::string_view("e_bp_multicore_4_cce_ucode_cfg"))
      << "6.20.2: the default value";
  const hldb::EnumConst *const value = hldb::getActual<hldb::EnumConst>(parameter->getExpr());
  ASSERT_NE(value, nullptr)
      << "6.19, 26.3: e_bp_multicore_4_cce_ucode_cfg is bound to the enumeration constant imported from bp_common_pkg";
  EXPECT_EQ(value->getName(), std::string_view("e_bp_multicore_4_cce_ucode_cfg"))
      << "6.19: the constant e_bp_multicore_4_cce_ucode_cfg";
}

// 23.2.2.2: wrappers/bp_multicore_4_cce_ucode_cfg.sv lines 27-67, the ports of wrapper in order.
TEST_F(BpMulticore4CceUcodeCfgTest, WrapperPorts) {
  const hldb::Module *const module = getModule("wrapper");
  ASSERT_NE(module, nullptr) << "module 'wrapper' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk_i", vpiInput},
      {"rt_clk_i", vpiInput},
      {"reset_i", vpiInput},
      {"my_did_i", vpiInput},
      {"host_did_i", vpiInput},
      {"mem_fwd_header_o", vpiOutput},
      {"mem_fwd_data_o", vpiOutput},
      {"mem_fwd_v_o", vpiOutput},
      {"mem_fwd_ready_and_i", vpiInput},
      {"mem_rev_header_i", vpiInput},
      {"mem_rev_data_i", vpiInput},
      {"mem_rev_v_i", vpiInput},
      {"mem_rev_ready_and_o", vpiOutput},
      {"mem_fwd_header_i", vpiInput},
      {"mem_fwd_data_i", vpiInput},
      {"mem_fwd_v_i", vpiInput},
      {"mem_fwd_ready_and_o", vpiOutput},
      {"mem_rev_header_o", vpiOutput},
      {"mem_rev_data_o", vpiOutput},
      {"mem_rev_v_o", vpiOutput},
      {"mem_rev_ready_and_i", vpiInput},
      {"dma_pkt_o", vpiOutput},
      {"dma_pkt_v_o", vpiOutput},
      {"dma_pkt_ready_and_i", vpiInput},
      {"dma_data_i", vpiInput},
      {"dma_data_v_i", vpiInput},
      {"dma_data_ready_and_o", vpiOutput},
      {"dma_data_o", vpiOutput},
      {"dma_data_v_o", vpiOutput},
      {"dma_data_ready_and_i", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 30u) << "23.2.2: 30 ports";
  for (size_t i = 0; i < 30u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.3.2.4, 23.10.2.2: wrappers/bp_multicore_4_cce_ucode_cfg.sv lines 70-73, 'bp_processor
// #(.bp_params_p(bp_params_p)) processor (.*);'
TEST_F(BpMulticore4CceUcodeCfgTest, WrapperProcessor) {
  const hldb::Module *const module = getModule("wrapper");
  ASSERT_NE(module, nullptr) << "23.2: module 'wrapper' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("processor", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'processor' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'processor' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("bp_processor")) << "23.3.2: processor is an instance of bp_processor";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module bp_processor is defined";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: processor has no parameter override";
  ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: processor overrides 1 parameters";
  {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "bp_params_p") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: processor overrides bp_params_p";
    EXPECT_EQ(text(found->getRhs()), std::string_view("bp_params_p")) << "23.10.2.2: .bp_params_p(bp_params_p)";
  }
}

// 26.2, 26.4: the packages wrappers/bp_multicore_4_cce_ucode_cfg.sv lines 15-19 import into wrapper.
TEST_F(BpMulticore4CceUcodeCfgTest, PackagesAreCompiled) {
  EXPECT_NE(getPackage("bp_common_pkg"), nullptr) << "26.2: package bp_common_pkg is compiled";
  EXPECT_NE(getPackage("bp_be_pkg"), nullptr) << "26.2: package bp_be_pkg is compiled";
  EXPECT_NE(getPackage("bp_me_pkg"), nullptr) << "26.2: package bp_me_pkg is compiled";
  EXPECT_NE(getPackage("bsg_noc_pkg"), nullptr) << "26.2: package bsg_noc_pkg is compiled";
  EXPECT_NE(getPackage("bsg_wormhole_router_pkg"), nullptr) << "26.2: package bsg_wormhole_router_pkg is compiled";
}

// bsg_array_reverse in the 'begin: hi2lo' branches of bp_common/src/v/bsg_parallel_in_serial_out_passthrough_
// dynamic.sv:69, bsg_serial_in_parallel_out_passthrough_dynamic.sv:83 and basejump_stl bsg_dataflow/bsg_parallel_
// in_serial_out_passthrough.sv:66 and bsg_serial_in_parallel_out_full.sv:49; bsg_and in bsg_async/bsg_async_fifo.sv:61;
// bsg_fifo_1r1w_small_hardened in bsg_dataflow/bsg_fifo_1r1w_small.sv:58; bsg_clkgate_optional under 'if
// (enable_clock_gating_p)' in bsg_mem/bsg_mem_1r1w_sync.sv:43, bsg_mem_1rw_sync.sv:29,
// bsg_mem_1rw_sync_mask_write_bit.sv:28 and bsg_mem_2r1w_sync.sv:43, bsg_mem_3r1w_sync.sv:48,
// bsg_mem_1rw_sync_mask_write_byte.sv:29; bsg_xor under 'if (bits_per_iter_p == 2)' in
// bsg_misc/bsg_idiv_iterative.sv:187. The macro BSG_ABSTRACT_MODULE(fn) writes 'if (0) fn not_used();', and
// bsg_lru_pseudo_tree_encode.sv:71 and bsg_array_concentrate_static.sv:24 pass it the misspelled names
// bsg_lru_psuedo_tree_encode and bsg_array_cocentrate_static (their position inside the macro body is not
// checked). None of these modules is in the .f file.
// 27.5, 23.3.2: an unelaborated design holds every generate branch, so a module named in a branch that is never
// selected is still looked up; it is declared nowhere in the compiled files and is reported. In an elaborated design
// only the selected branches are instantiated, and these reports are not expected.
TEST_F(BpMulticore4CceUcodeCfgTest, UndefinedModulesInGenerateBranchesAreReported) {
  if (m_design->getElaborated())
    GTEST_SKIP() << "the design is elaborated; only selected branches remain. Fix pending.";
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"bsg_array_reverse", 69, 7},
      {"bsg_array_reverse", 83, 7},
      {"bsg_and", 61, 8},
      {"bsg_fifo_1r1w_small_hardened", 58, 7},
      {"bsg_array_reverse", 66, 7},
      {"bsg_array_reverse", 49, 7},
      {"bsg_clkgate_optional", 43, 8},
      {"bsg_clkgate_optional", 29, 8},
      {"bsg_clkgate_optional", 28, 8},
      {"bsg_clkgate_optional", 48, 8},
      {"bsg_xor", 187, 7},
      {"bsg_lru_psuedo_tree_encode", 0, 0},
      {"bsg_array_cocentrate_static", 0, 0},
  };
  for (const Expected &e : expected) {
    const Event *const event = (e.m_line == 0)
                                   ? findEvent(EventType::UnsupportedTypespec, e.m_name)
                                   : findEvent(EventType::UnsupportedTypespec, e.m_name, e.m_line, e.m_column);
    EXPECT_NE(event, nullptr) << "23.3.2: the module " << e.m_name << " is declared nowhere in the compiled files";
  }
}

// 23.3.2.3: external/basejump_stl/bsg_async/bsg_launch_sync_sync.sv lines 201-218 -- the macros
// blss_if_clause and blssar_if_clause write 'bsg_launch_sync_sync_..._unit blss (.iclk_i, .iclk_reset_i,
// .oclk_i, ...)'. They are expanded in the generate blocks of bsg_launch_sync_sync (lines 253 on), after
// its ports iclk_i, iclk_reset_i and oclk_i (lines 224-226), so each implicit connection binds to the port
// of the same name.
TEST_F(BpMulticore4CceUcodeCfgTest, ImplicitPortConnectionsInMacroExpansions) {
  size_t instances = 0;
  for (const hldb::Any *const object : m_session->getDatabase().getObjects()) {
    const hldb::RefInstance *const instance = any_cast<hldb::RefInstance>(object);
    if ((instance == nullptr) || (instance->getName() != "blss")) continue;
    const std::string_view file = instance->getFile();
    const std::string_view suffix = "bsg_launch_sync_sync.sv";
    if ((file.size() < suffix.size()) || (file.substr(file.size() - suffix.size()) != suffix)) continue;
    ++instances;
    for (const std::string_view port : {"iclk_i", "iclk_reset_i", "oclk_i"}) {
      const hldb::NamedArgument *const argument = getArgument(instance, port);
      ASSERT_NE(argument, nullptr) << "23.3.2.3: blss connects ." << port;
      const hldb::Any *const actual = hldb::getActual(argument->getHighConn());
      ASSERT_NE(actual, nullptr) << "23.3.2.3: ." << port << " binds to a declaration";
      EXPECT_EQ(actual->getName(), port) << "23.3.2.3: ." << port << " binds to the port " << port;
    }
  }
  EXPECT_GT(instances, 0u) << "23.3.2: the instances blss of bsg_launch_sync_sync";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
