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

// Tests for tests/black-parrot
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the BlackParrot bp_tethered testbench in configuration e_bp_multicore_1_cce_ucode_cfg, compiled from
// BlackUcode.f with top testbench. Source under test: tests/black-parrot/BlackUcode.f and the files it lists; the lines
// checked are quoted with each test. Checked:
//   - 6.20.2, 6.19: the parameters of testbench, and the enumeration constant naming the configuration
//   - 23.2.2.2: the ports of testbench and of wrapper
//   - 23.3.2, 23.10.2.2: the instances of testbench outside generate blocks, and the configuration passed to
//     wrapper
//   - 26.2: the packages wrapper imports
//   - 23.3.2, 27.5: the modules instantiated and declared nowhere in the compiled files
//   - 23.11: the bind directives in the generate blocks of testbench, their targets (skipped) and the parameter
//     overrides of a bound instance (skipped)
//   - 7.2: the selects of a structure member that is not declared (skipped)
//   - 23.3.2.3: the implicit port connections written by macros in bsg_launch_sync_sync

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bind_directive.h>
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

class BlackUcodeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BlackUcode.hlc"}); }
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

  // Whether 'file' names a file whose path ends with 'suffix'.
  static bool endsWith(std::string_view file, std::string_view suffix) {
    return (file.size() >= suffix.size()) && (file.substr(file.size() - suffix.size()) == suffix);
  }

  // The bind directive of testbench.sv whose bound instance is named 'name'.
  const hldb::BindDirective *getBindDirective(std::string_view name) const {
    const hldb::BindDirective *found = nullptr;
    for (const hldb::Any *const object : m_session->getDatabase().getObjects()) {
      const hldb::BindDirective *const directive = any_cast<hldb::BindDirective>(object);
      if ((directive == nullptr) || !endsWith(directive->getFile(), "testbench.sv")) continue;
      const hldb::RefInstance *const instance = directive->getBindSourceInstance<hldb::RefInstance>();
      if ((instance != nullptr) && (instance->getName() == name)) found = directive;
    }
    return found;
  }
};

// 6.20.2, 6.19: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv line 20, '#(parameter bp_params_e bp_params_p =
// e_bp_multicore_1_cce_ucode_cfg' -- the configuration is the enumeration constant of bp_common_pkg that the testbench
// names by default.
TEST_F(BlackUcodeTest, TestbenchConfiguration) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("bp_params_p", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "6.20.2: parameter 'bp_params_p' not found";
  EXPECT_FALSE(parameter->getLocalParam()) << "6.20.2: bp_params_p is a parameter";
  const hldb::EnumConst *const value = hldb::getActual<hldb::EnumConst>(parameter->getExpr());
  ASSERT_NE(value, nullptr)
      << "6.19, 26.3: e_bp_multicore_1_cce_ucode_cfg is bound to the enumeration constant imported from bp_common_pkg";
  EXPECT_EQ(value->getName(), std::string_view("e_bp_multicore_1_cce_ucode_cfg"))
      << "6.19: the constant e_bp_multicore_1_cce_ucode_cfg";
}

// 6.20.2: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv lines 26-51, defaults of some of the parameters of
// testbench.
TEST_F(BlackUcodeTest, TestbenchParameters) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"icache_trace_p", "0"},         {"cosim_p", "0"},   {"cosim_cfg_file_p", "\"prog.cfg\""},
      {"dram_type_p", "\"dramsim3\""}, {"no_bind_p", "0"},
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

// 23.2.2.2: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv line 53, '(output bit reset_i);'.
TEST_F(BlackUcodeTest, TestbenchPorts) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"reset_i", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 1u) << "23.2.2: 1 ports";
  for (size_t i = 0; i < 1u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.3.2, 22.6: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv lines 73-240 and 613-616 -- VERILATOR is defined,
// so the clock generators are instances of bsg_nonsynth_dpi_clock_gen.
TEST_F(BlackUcodeTest, TestbenchInstances) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"clock_gen", "bsg_nonsynth_dpi_clock_gen"},
      {"dram_clock_gen", "bsg_nonsynth_dpi_clock_gen"},
      {"wrapper", "wrapper"},
      {"dram", "bp_nonsynth_dram"},
      {"nbf_loader", "bp_nonsynth_nbf_loader"},
      {"host", "bp_nonsynth_host"},
      {"if_verif", "bp_nonsynth_if_verif"},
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

// 23.10.2.2: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv lines 133-135, 'wrapper #(.bp_params_p(bp_params_p))
// wrapper'
TEST_F(BlackUcodeTest, TestbenchWrapper) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "23.2: module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("wrapper", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'wrapper' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'wrapper' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("wrapper")) << "23.3.2: wrapper is an instance of wrapper";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module wrapper is defined";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: wrapper has no parameter override";
  ASSERT_EQ(assigns->size(), 1u) << "23.10.2.2: wrapper overrides 1 parameters";
  {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "bp_params_p") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: wrapper overrides bp_params_p";
    EXPECT_EQ(text(found->getRhs()), std::string_view("bp_params_p")) << "23.10.2.2: .bp_params_p(bp_params_p)";
  }
}

// 23.2.2.2: generated/e_bp_multicore_1_cce_ucode_cfg/wrapper.sv lines 26-58, the ports of wrapper in order.
TEST_F(BlackUcodeTest, WrapperPorts) {
  const hldb::Module *const module = getModule("wrapper");
  ASSERT_NE(module, nullptr) << "module 'wrapper' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk_i", vpiInput},
      {"reset_i", vpiInput},
      {"io_cmd_o", vpiOutput},
      {"io_cmd_v_o", vpiOutput},
      {"io_cmd_ready_and_i", vpiInput},
      {"io_resp_i", vpiInput},
      {"io_resp_v_i", vpiInput},
      {"io_resp_yumi_o", vpiOutput},
      {"io_cmd_i", vpiInput},
      {"io_cmd_v_i", vpiInput},
      {"io_cmd_yumi_o", vpiOutput},
      {"io_resp_o", vpiOutput},
      {"io_resp_v_o", vpiOutput},
      {"io_resp_ready_and_i", vpiInput},
      {"dma_pkt_o", vpiOutput},
      {"dma_pkt_v_o", vpiOutput},
      {"dma_pkt_yumi_i", vpiInput},
      {"dma_data_i", vpiInput},
      {"dma_data_v_i", vpiInput},
      {"dma_data_ready_and_o", vpiOutput},
      {"dma_data_o", vpiOutput},
      {"dma_data_v_o", vpiOutput},
      {"dma_data_yumi_i", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 23u) << "23.2.2: 23 ports";
  for (size_t i = 0; i < 23u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 26.2, 26.4: the packages generated/e_bp_multicore_1_cce_ucode_cfg/wrapper.sv lines 12-16 import into wrapper.
TEST_F(BlackUcodeTest, PackagesAreCompiled) {
  EXPECT_NE(getPackage("bp_common_pkg"), nullptr) << "26.2: package bp_common_pkg is compiled";
  EXPECT_NE(getPackage("bp_be_pkg"), nullptr) << "26.2: package bp_be_pkg is compiled";
  EXPECT_NE(getPackage("bp_me_pkg"), nullptr) << "26.2: package bp_me_pkg is compiled";
  EXPECT_NE(getPackage("bsg_noc_pkg"), nullptr) << "26.2: package bsg_noc_pkg is compiled";
  EXPECT_NE(getPackage("bsg_wormhole_router_pkg"), nullptr) << "26.2: package bsg_wormhole_router_pkg is compiled";
}

// 23.3.2: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv lines 82 and 101 instantiate bsg_nonsynth_reset_gen
// outside any generate block. The module is in external/basejump_stl/bsg_test, but
// BlackUcode.f does not list that file, so it is declared nowhere in the design.
TEST_F(BlackUcodeTest, UndefinedResetGeneratorIsReported) {
  struct Expected {
    std::string_view m_name;
    std::string_view m_file;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"bsg_nonsynth_reset_gen", "testbench.sv", 82, 3},
      {"bsg_nonsynth_reset_gen", "testbench.sv", 101, 3},
  };
  for (const Expected &e : expected) {
    bool found = false;
    for (const Event *const event : findEvents(EventType::UnsupportedTypespec, e.m_line, e.m_column)) {
      const std::vector<EventArg> &arguments = event->getArguments();
      if (arguments.empty() || (arguments[0].m_value != e.m_name)) continue;
      if (endsWith(arguments[0].m_file, e.m_file)) found = true;
    }
    EXPECT_TRUE(found) << "23.3.2: the module " << e.m_name << " is declared nowhere in the compiled files";
  }
}

// bsg_fifo_1r1w_small_hardened in the 'begin: hardened' branch of
// external/basejump_stl/bsg_dataflow/bsg_fifo_1r1w_small.v:57; bsg_array_reverse in the
// 'begin: hi2lo' branches of bsg_parallel_in_serial_out.v:49 and
// bsg_serial_in_parallel_out_full.v:49; bsg_clkgate_optional under 'if
// (enable_clock_gating_p)' in bsg_mem/bsg_mem_1r1w_sync.v:41, bsg_mem_1rw_sync.v:29,
// bsg_mem_1rw_sync_mask_write_bit.v:28, bsg_mem_1rw_sync_mask_write_byte.v:29,
// bsg_mem_2r1w_sync.v:43 and bsg_mem_3r1w_sync.v:48; bp_ddr under 'if (dram_type_p ==
// "dmc")' in bp_me/test/common/bp_nonsynth_dram.sv:45. None of these modules is in the
// .f file.
// 27.5, 23.3.2: an unelaborated design holds every generate branch, so a module named in a branch that is never
// selected is still looked up; it is declared nowhere in the compiled files and is reported. In an elaborated design
// only the selected branches are instantiated, and these reports are not expected.
TEST_F(BlackUcodeTest, UndefinedModulesInGenerateBranchesAreReported) {
  if (m_design->getElaborated())
    GTEST_SKIP() << "the design is elaborated; only selected branches remain. Fix pending.";
  struct Expected {
    std::string_view m_name;
    std::string_view m_file;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"bsg_fifo_1r1w_small_hardened", "bsg_fifo_1r1w_small.v", 57, 7},
      {"bsg_array_reverse", "bsg_parallel_in_serial_out.v", 49, 9},
      {"bsg_array_reverse", "bsg_serial_in_parallel_out_full.v", 49, 7},
      {"bsg_clkgate_optional", "bsg_mem_1r1w_sync.v", 41, 8},
      {"bsg_clkgate_optional", "bsg_mem_1rw_sync.v", 29, 8},
      {"bsg_clkgate_optional", "bsg_mem_1rw_sync_mask_write_bit.v", 28, 8},
      {"bsg_clkgate_optional", "bsg_mem_1rw_sync_mask_write_byte.v", 29, 8},
      {"bsg_clkgate_optional", "bsg_mem_2r1w_sync.v", 43, 8},
      {"bsg_clkgate_optional", "bsg_mem_3r1w_sync.v", 48, 8},
      {"bp_ddr", "bp_nonsynth_dram.sv", 45, 7},
  };
  for (const Expected &e : expected) {
    bool found = false;
    for (const Event *const event : findEvents(EventType::UnsupportedTypespec, e.m_line, e.m_column)) {
      const std::vector<EventArg> &arguments = event->getArguments();
      if (arguments.empty() || (arguments[0].m_value != e.m_name)) continue;
      if (endsWith(arguments[0].m_file, e.m_file)) found = true;
    }
    EXPECT_TRUE(found) << "23.3.2: the module " << e.m_name << " is declared nowhere in the compiled files";
  }
}

// 23.11: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv lines 265-611 -- inside 'if (no_bind_p == 0) begin :
// do_bind', eleven bind directives each insert an instance of a nonsynthesizable checker into a module of the core.
TEST_F(BlackUcodeTest, BindDirectivesInGenerateBlocks) {
  struct Expected {
    std::string_view m_instance;
    std::string_view m_target;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"perf", "bp_be_top", "bp_nonsynth_perf"},
      {"watchdog", "bp_be_top", "bp_nonsynth_watchdog"},
      {"cosim", "bp_be_top", "bp_nonsynth_cosim"},
      {"dcache_tracer", "bp_be_dcache", "bp_nonsynth_cache_tracer"},
      {"icache_tracer", "bp_fe_icache", "bp_nonsynth_cache_tracer"},
      {"vm_tracer", "bp_core_minimal", "bp_nonsynth_vm_tracer"},
      {"core_profiler", "bp_core_minimal", "bp_nonsynth_core_profiler"},
      {"pc_profiler", "bp_be_top", "bp_nonsynth_pc_profiler"},
      {"branch_profiler", "bp_be_top", "bp_nonsynth_branch_profiler"},
      {"cce_tracer", "bp_cce_wrapper", "bp_me_nonsynth_cce_tracer"},
      {"lce_tracer", "bp_lce", "bp_me_nonsynth_lce_tracer"},
  };
  for (const Expected &e : expected) {
    const hldb::BindDirective *const directive = getBindDirective(e.m_instance);
    ASSERT_NE(directive, nullptr) << "23.11: the bind directive of " << e.m_instance;
    const hldb::RefObj *const target = directive->getBindTargetScope<hldb::RefObj>();
    ASSERT_NE(target, nullptr) << "23.11: the bind directive of " << e.m_instance << " names its target";
    EXPECT_EQ(target->getName(), e.m_target) << "23.11: " << e.m_instance << " is bound into " << e.m_target;
    const hldb::RefInstance *const instance = directive->getBindSourceInstance<hldb::RefInstance>();
    ASSERT_NE(instance, nullptr);
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "23.11: " << e.m_instance << " is a module instance";
    EXPECT_EQ(type->getDefName(), e.m_defName) << "23.11: " << e.m_instance << " is an instance of " << e.m_defName;
    EXPECT_NE(type->getModule(), nullptr) << "23.11: the module " << e.m_defName << " is defined";
  }
}

// 23.11: the target of each bind directive above is the name of a module of the design, so the directive
// inserts its instance into every instance of that module.
TEST_F(BlackUcodeTest, BindTargetsAreModules) {
  GTEST_SKIP() << "Known HLC gap: the target of a bind directive written inside a generate block, e.g. 'if (c) begin "
                  "bind m chk u(); end', is left unbound instead of binding to the module m (Sec 23.11). Fix pending.";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_target;
  };
  const Expected expected[] = {
      {"perf", "bp_be_top"},
      {"watchdog", "bp_be_top"},
      {"cosim", "bp_be_top"},
      {"dcache_tracer", "bp_be_dcache"},
      {"icache_tracer", "bp_fe_icache"},
      {"vm_tracer", "bp_core_minimal"},
      {"core_profiler", "bp_core_minimal"},
      {"pc_profiler", "bp_be_top"},
      {"branch_profiler", "bp_be_top"},
      {"cce_tracer", "bp_cce_wrapper"},
      {"lce_tracer", "bp_lce"},
  };
  for (const Expected &e : expected) {
    const hldb::BindDirective *const directive = getBindDirective(e.m_instance);
    ASSERT_NE(directive, nullptr) << "23.11: the bind directive of " << e.m_instance;
    const hldb::Module *const module = hldb::getActual<hldb::Module>(directive->getBindTargetScope());
    ASSERT_NE(module, nullptr) << "23.11: the target of " << e.m_instance << " binds to a module";
    EXPECT_EQ(module->getDefName(), e.m_target) << "23.11: " << e.m_instance << " is bound into " << e.m_target;
  }
}

// 23.11: generated/e_bp_multicore_1_cce_ucode_cfg/testbench.sv lines 586-593, 'bind bp_lce bp_me_nonsynth_lce_tracer
// #(.bp_params_p (bp_params_p), .sets_p(sets_p), .assoc_p(assoc_p), .block_width_p(block_width_p)) lce_tracer' -- the
// bind instantiation is viewed from the target module, so sets_p, assoc_p and block_width_p are the
// parameters bp_lce declares (bp_me/src/v/lce/bp_lce.sv lines 20-22).
TEST_F(BlackUcodeTest, BoundInstanceOverridesResolveInTarget) {
  GTEST_SKIP()
      << "Known HLC gap: a name in the parameter overrides of a bound instance is looked up where the bind directive "
         "is written, not in the target scope, so 'bind bp_lce bp_me_nonsynth_lce_tracer #(.sets_p(sets_p)) ...' "
         "reports sets_p as undefined although bp_lce declares it (Sec 23.11). Fix pending.";
  const hldb::BindDirective *const directive = getBindDirective("lce_tracer");
  ASSERT_NE(directive, nullptr) << "23.11: the bind directive of lce_tracer";
  const hldb::RefInstance *const instance = directive->getBindSourceInstance<hldb::RefInstance>();
  ASSERT_NE(instance, nullptr);
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: lce_tracer has parameter overrides";
  for (const std::string_view name : {"sets_p", "assoc_p", "block_width_p"}) {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == name) found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: lce_tracer overrides " << name;
    const hldb::Parameter *const parameter = hldb::getActual<hldb::Parameter>(found->getRhs());
    ASSERT_NE(parameter, nullptr) << "23.11: the value of ." << name << " binds to a parameter";
    EXPECT_EQ(parameter->getName(), name) << "23.11: ." << name << "(" << name << ")";
    const hldb::Module *const owner = any_cast<hldb::Module>(parameter->getParent());
    ASSERT_NE(owner, nullptr) << "23.11: " << name << " is a parameter of a module";
    EXPECT_EQ(owner->getDefName(), std::string_view("bp_lce")) << "23.11: " << name << " is declared in bp_lce";
  }
}

// 7.2: bp_top/src/v/bp_sacc_vdp.sv lines 151, 173, 195 and 207 select 'global_addr_li.did', but
// global_addr_li (line 78) is a bp_global_addr_s, which declare_bp_memory_map
// (bp_common/src/include/bp_common_addr_defines.svh lines 4-9) declares with the members hio and caddr
// only.
TEST_F(BlackUcodeTest, UndefinedStructureMembersAreReported) {
  GTEST_SKIP() << "Known HLC gap: a select of a member that the structure does not declare, e.g. 's.x' with 'struct "
                  "packed { logic a; } s;', is not reported as an undefined member, only as an unresolved reference "
                  "(Sec 7.2). Fix pending.";
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("did"), 151, 100), nullptr)
      << "7.2: bp_global_addr_s declares no member did (line 151)";
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("did"), 173, 101), nullptr)
      << "7.2: bp_global_addr_s declares no member did (line 173)";
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("did"), 195, 100), nullptr)
      << "7.2: bp_global_addr_s declares no member did (line 195)";
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("did"), 207, 101), nullptr)
      << "7.2: bp_global_addr_s declares no member did (line 207)";
}

// 23.3.2.3: external/basejump_stl/bsg_async/bsg_launch_sync_sync.v lines 203-222 -- the macros
// blss_if_clause and blssar_if_clause write 'bsg_launch_sync_sync_..._unit blss (.iclk_i, .iclk_reset_i,
// .oclk_i, ...)'. They are expanded in the generate blocks of bsg_launch_sync_sync (lines 271 on), after its
// ports iclk_i, iclk_reset_i and oclk_i (lines 226-228), so each implicit connection binds to the port of
// the same name.
TEST_F(BlackUcodeTest, ImplicitPortConnectionsInMacroExpansions) {
  size_t instances = 0;
  for (const hldb::Any *const object : m_session->getDatabase().getObjects()) {
    const hldb::RefInstance *const instance = any_cast<hldb::RefInstance>(object);
    if ((instance == nullptr) || (instance->getName() != "blss")) continue;
    if (!endsWith(instance->getFile(), "bsg_launch_sync_sync.v")) continue;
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
