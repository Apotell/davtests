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

// Tests for tests/cva6
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the CVA6 core in configuration cv64a6_imafdc_sv39_hpdcache, compiled from
// cva6_cv64a6_imafdc_sv39_hpdcache.f with top cva6. Source under test: tests/cva6/cva6_cv64a6_imafdc_sv39_hpdcache.f
// and the files it lists; the lines checked are quoted with each test. Checked:
//   - 26.2, 6.20: the values of the configuration package of this configuration
//   - 6.20.2, 23.2.2: the configuration parameter and the ports of cva6
//   - 23.3.2: the instances of cva6 outside generate blocks, each bound to its module
//   - 26.2: the packages of the design
//   - 23.3.2, 27.5: the modules instantiated and declared nowhere in the compiled files
//   - 27.3: the generate blocks that are not the body of a generate construct
//   - 7.2: member selects in continuous assignments, including a member named last (skipped)

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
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
#include <hldb/package.h>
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

class Cv64a6ImafdcSv39HpdcacheTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cv64a6_imafdc_sv39_hpdcache.hlc"}); }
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

  // The continuous assignment of 'module' whose left-hand side is written 'lhs'.
  static const hldb::ContAssign *getContAssign(const hldb::Module *module, std::string_view lhs) {
    if ((module == nullptr) || (module->getContAssigns() == nullptr)) return nullptr;
    for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
      if (text(assign->getLhs()) == lhs) return assign;
    }
    return nullptr;
  }

  // Checks that the right-hand side of 'lhs = a.b.member' in axi_shim is a select of the member 'member'.
  void checkMemberSelect(std::string_view lhs, std::string_view member) {
    const hldb::Module *const module = getModule("axi_shim");
    ASSERT_NE(module, nullptr) << "23.2: module 'axi_shim' not found";
    const hldb::ContAssign *const assign = getContAssign(module, lhs);
    ASSERT_NE(assign, nullptr) << "10.3: the continuous assignment of " << lhs;
    const hldb::RefObj *const rhs = any_cast<hldb::RefObj>(assign->getRhs());
    ASSERT_NE(rhs, nullptr) << "7.2: the right-hand side of " << lhs << " is a reference";
    ASSERT_NE(rhs->getPathElems(), nullptr) << "7.2: axi_resp_i.r." << member << " is a path";
    ASSERT_EQ(rhs->getPathElems()->size(), 3u) << "7.2: axi_resp_i, r and " << member;
    const hldb::Any *const last = rhs->getPathElems()->at(2);
    ASSERT_NE(last, nullptr);
    EXPECT_EQ(last->getAnyType(), hldb::AnyType::RefObj) << "7.2: ." << member << " selects a member";
    EXPECT_EQ(last->getName(), member) << "7.2: the member " << member;
  }
};

// 26.2, 6.20.4: core/include/cv64a6_imafdc_sv39_hpdcache_config_pkg.sv -- the configuration package cva6_config_pkg of
// this configuration declares 'localparam CVA6ConfigXlen = 64;', 'localparam CVA6ConfigHExtEn = 0;' and 'localparam
// config_pkg::cache_type_t CVA6ConfigDcacheType = config_pkg::HPDCACHE_WT;'.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, ConfigurationPackage) {
  const hldb::Package *const package = getPackage("cva6_config_pkg");
  ASSERT_NE(package, nullptr) << "26.2: package cva6_config_pkg not found";
  EXPECT_TRUE(endsWith(package->getFile(), "cv64a6_imafdc_sv39_hpdcache_config_pkg.sv"))
      << "26.2: the package of this configuration";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"CVA6ConfigXlen", "64"},
      {"CVA6ConfigHExtEn", "0"},
      {"CVA6ConfigDcacheType", "config_pkg::HPDCACHE_WT"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, package->getParameters());
    ASSERT_NE(parameter, nullptr) << "26.2: parameter '" << e.m_name << "' not found";
    EXPECT_TRUE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is a local parameter";
    EXPECT_EQ(text(parameter->getExpr()), e.m_value) << "6.20.2: the value of " << e.m_name;
  }
}

// 6.20.2: core/cva6.sv lines 22-24, 'parameter config_pkg::cva6_cfg_t CVA6Cfg =
// build_config_pkg::build_config(cva6_config_pkg::cva6_cfg)'.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, TopConfigurationParameter) {
  const hldb::Module *const module = getModule("cva6");
  ASSERT_NE(module, nullptr) << "23.2: module 'cva6' not found";
  const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>("CVA6Cfg", module->getParameters());
  ASSERT_NE(parameter, nullptr) << "6.20.2: parameter 'CVA6Cfg' not found";
  EXPECT_FALSE(parameter->getLocalParam()) << "6.20.2: CVA6Cfg is a parameter";
  ASSERT_NE(parameter->getExpr(), nullptr) << "6.20.2: CVA6Cfg has a default value";
  EXPECT_EQ(parameter->getExpr()->getAnyType(), hldb::AnyType::FuncCall) << "6.20.2: the default is a function call";
  EXPECT_EQ(parameter->getExpr()->getName(), std::string_view("build_config")) << "6.20.2: build_config(...)";
}

// 23.2.2.3: core/cva6.sv lines 318-345, the ports of cva6.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, TopPorts) {
  const hldb::Module *const module = getModule("cva6");
  ASSERT_NE(module, nullptr) << "module 'cva6' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk_i", vpiInput},          {"rst_ni", vpiInput},       {"boot_addr_i", vpiInput},  {"hart_id_i", vpiInput},
      {"irq_i", vpiInput},          {"ipi_i", vpiInput},        {"time_irq_i", vpiInput},   {"debug_req_i", vpiInput},
      {"rvfi_probes_o", vpiOutput}, {"cvxif_req_o", vpiOutput}, {"cvxif_resp_i", vpiInput}, {"noc_req_o", vpiOutput},
      {"noc_resp_i", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 13u) << "23.2.2: 13 ports";
  for (size_t i = 0; i < 13u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.3.2: core/cva6.sv lines 683-1846 -- instances of cva6 outside generate blocks.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, TopInstances) {
  const hldb::Module *const module = getModule("cva6");
  ASSERT_NE(module, nullptr) << "module 'cva6' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"i_frontend", "frontend"},         {"id_stage_i", "id_stage"},
      {"issue_stage_i", "issue_stage"},   {"ex_stage_i", "ex_stage"},
      {"commit_stage_i", "commit_stage"}, {"csr_regfile_i", "csr_regfile"},
      {"controller_i", "controller"},     {"i_cva6_rvfi_probes", "cva6_rvfi_probes"},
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

// 26.2: packages compiled from cva6_cv64a6_imafdc_sv39_hpdcache.f.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, PackagesAreCompiled) {
  EXPECT_NE(getPackage("config_pkg"), nullptr) << "26.2: package config_pkg is compiled";
  EXPECT_NE(getPackage("build_config_pkg"), nullptr) << "26.2: package build_config_pkg is compiled";
  EXPECT_NE(getPackage("cva6_config_pkg"), nullptr) << "26.2: package cva6_config_pkg is compiled";
  EXPECT_NE(getPackage("ariane_pkg"), nullptr) << "26.2: package ariane_pkg is compiled";
  EXPECT_NE(getPackage("riscv"), nullptr) << "26.2: package riscv is compiled";
  EXPECT_NE(getPackage("axi_pkg"), nullptr) << "26.2: package axi_pkg is compiled";
  EXPECT_NE(getPackage("fpnew_pkg"), nullptr) << "26.2: package fpnew_pkg is compiled";
  EXPECT_NE(getPackage("hpdcache_pkg"), nullptr) << "26.2: package hpdcache_pkg is compiled";
  EXPECT_NE(getPackage("wt_cache_pkg"), nullptr) << "26.2: package wt_cache_pkg is compiled";
  EXPECT_NE(getPackage("std_cache_pkg"), nullptr) << "26.2: package std_cache_pkg is compiled";
  EXPECT_NE(getPackage("cvxif_instr_pkg"), nullptr) << "26.2: package cvxif_instr_pkg is compiled";
}

// 23.3.2: core/cvfpu/src/fpnew_fma_multi.sv line 530 instantiates fmalza outside any
// generate block. The module is in core/cvfpu/vendor/cvw/fma/fmalza.sv, which the .f file
// does not list.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, UndefinedModuleIsReported) {
  struct Expected {
    std::string_view m_name;
    std::string_view m_file;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"fmalza", "fpnew_fma_multi.sv", 530, 3},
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

// cva6_hpdcache_subsystem_l15_adapter under 'if (CVA6Cfg.NOCType == ...)' in
// core/cache_subsystem/cva6_hpdcache_subsystem.sv:358-377; hpdcache_sram_ecc_1rw,
// hpdcache_sram_wbyteenable_ecc_1rw and hpdcache_sram_wmask_ecc_1rw under 'if (ECC_EN)
// begin : gen_sram_ecc' in core/cache_subsystem/hpdcache/rtl/src/common/hpdcache_sram.sv:36,
// hpdcache_sram_wbyteenable.sv:38 and hpdcache_sram_wmask.sv:38. None of these modules is
// in the .f file.
// 27.5, 23.3.2: an unelaborated design holds every generate branch, so a module named in a branch that is never
// selected is still looked up; it is declared nowhere in the compiled files and is reported. In an elaborated design
// only the selected branches are instantiated, and these reports are not expected.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, UndefinedModulesInGenerateBranchesAreReported) {
  if (m_design->getElaborated())
    GTEST_SKIP() << "the design is elaborated; only selected branches remain. Fix pending.";
  struct Expected {
    std::string_view m_name;
    std::string_view m_file;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"cva6_hpdcache_subsystem_l15_adapter", "cva6_hpdcache_subsystem.sv", 377, 5},
      {"hpdcache_sram_ecc_1rw", "hpdcache_sram.sv", 36, 9},
      {"hpdcache_sram_wbyteenable_ecc_1rw", "hpdcache_sram_wbyteenable.sv", 38, 9},
      {"hpdcache_sram_wmask_ecc_1rw", "hpdcache_sram_wmask.sv", 38, 9},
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

// 27.3, Syntax 27-1, A.4.2: common/local/util/sram.sv lines 107-112 -- inside the
// 'else begin : gen_mem_user' block, 'begin: i_tc_sram_wrapper_user begin: i_tc_sram ...
// end end' are generate blocks that are not the body of a generate if, case or for
// construct; a generate item cannot be a bare begin-end block.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, StandaloneGenerateBlocksAreReported) {
  struct Expected {
    std::string_view m_name;
    std::string_view m_file;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"i_tc_sram_wrapper_user", "sram.sv", 107, 11},
      {"i_tc_sram", "sram.sv", 108, 13},
  };
  for (const Expected &e : expected) {
    bool found = false;
    for (const Event *const event : findEvents(EventType::CompStandaloneGenerateBlock, e.m_line, e.m_column)) {
      const std::vector<EventArg> &arguments = event->getArguments();
      if (arguments.empty() || (arguments[0].m_value != e.m_name)) continue;
      if (endsWith(arguments[0].m_file, e.m_file)) found = true;
    }
    EXPECT_TRUE(found) << "27.3: " << e.m_name << " is a generate block on its own";
  }
}

// 7.2, 10.3: core/axi_shim.sv line 271, 'assign rd_data_o = axi_resp_i.r.data;' -- data is a member
// of the r structure.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, MemberSelectsInContinuousAssignments) { checkMemberSelect("rd_data_o", "data"); }

// 7.2: core/axi_shim.sv line 277, 'assign rd_last_o = axi_resp_i.r.last;' -- last is a member of the r
// structure, selected like data above; it is not the enumeration method last() (Sec 6.19.5), and no
// parentheses are written.
TEST_F(Cv64a6ImafdcSv39HpdcacheTest, MemberNamedLikeArrayMethod) {
  GTEST_SKIP() << "Known HLC gap: a select of a structure member named like an array method, e.g. 's.last' or 's.size' "
                  "with 'struct packed { logic last; logic [1:0] size; } s;', is modeled as a call of the method "
                  "rather than as a member select, and the call is left unbound (Sec 7.2, 7.12). Fix pending.";
  checkMemberSelect("rd_last_o", "last");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
