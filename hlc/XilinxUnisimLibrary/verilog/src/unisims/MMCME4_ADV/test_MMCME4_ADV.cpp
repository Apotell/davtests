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

// Tests for tests/XilinxUnisimLibrary/verilog/src/unisims/MMCME4_ADV.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the Xilinx simulation model MMCME4_ADV, compiled with glbl.v and no macro defined.
// Sources under test: tests/XilinxUnisimLibrary/verilog/src/glbl.v and
// tests/XilinxUnisimLibrary/verilog/src/unisims/MMCME4_ADV.v.
// Checked:
//   - 23.2.2.2: the ports
//   - 6.20.2: the parameters of the parameter port list and their defaults
//   - 6.20.4, 22.6: the frequency limits are local parameters, the XIL_TIMING-only LOC is not declared
//   - 13.3, 13.4: the tasks and functions
//   - 22.5.1, 13.4: the width of round_frac, set by a macro
//   - 13.4, 6.8: the signed argument of mmcm_phase
//   - 6.20.2: the parameters of glbl
//   - the design compiles without errors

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
#include <hldb/disable.h>
#include <hldb/event_control.h>
#include <hldb/for_stmt.h>
#include <hldb/function.h>
#include <hldb/if_else.h>
#include <hldb/if_stmt.h>
#include <hldb/indexed_part_select.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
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
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>
#include <hldb/while_stmt.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class MMCME4ADVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "MMCME4_ADV.hlc"}); }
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
                                                                {vpiCaseNeqOp, "!=="},
                                                                {vpiArithRShiftOp, ">>>"},
                                                                {vpiArithLShiftOp, "<<<"},
                                                                {vpiDivOp, "/"},
                                                                {vpiModOp, "%"},
                                                                {vpiPlusOp, "+"},
                                                                {vpiUnaryOrOp, "|"}};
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
        if (!block->getName().empty()) out += " : " + std::string(block->getName());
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
      case hldb::AnyType::WhileStmt: {
        const hldb::WhileStmt *const loop = any_cast<hldb::WhileStmt>(s);
        return "while (" + bare(loop->getCondition()) + ") " + stmt(loop->getStmt());
      }
      case hldb::AnyType::Disable: return "disable " + text(any_cast<hldb::Disable>(s)->getExpr()) + ";";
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

  // The net or variable 'name' declared in 'module'.
  static const hldb::Any *getDecl(const hldb::Module *module, std::string_view name) {
    if (const hldb::Net *const net = hldb::findByName<hldb::Net>(name, module->getNets())) return net;
    return hldb::findByName<hldb::Variable>(name, module->getVariables());
  }
};

// 23.2.2.2: lines 106-143 -- the ANSI ports of MMCME4_ADV, in the order written.
TEST_F(MMCME4ADVTest, Ports) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "module 'MMCME4_ADV' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"CDDCDONE", vpiOutput},
      {"CLKFBOUT", vpiOutput},
      {"CLKFBOUTB", vpiOutput},
      {"CLKFBSTOPPED", vpiOutput},
      {"CLKINSTOPPED", vpiOutput},
      {"CLKOUT0", vpiOutput},
      {"CLKOUT0B", vpiOutput},
      {"CLKOUT1", vpiOutput},
      {"CLKOUT1B", vpiOutput},
      {"CLKOUT2", vpiOutput},
      {"CLKOUT2B", vpiOutput},
      {"CLKOUT3", vpiOutput},
      {"CLKOUT3B", vpiOutput},
      {"CLKOUT4", vpiOutput},
      {"CLKOUT5", vpiOutput},
      {"CLKOUT6", vpiOutput},
      {"DO", vpiOutput},
      {"DRDY", vpiOutput},
      {"LOCKED", vpiOutput},
      {"PSDONE", vpiOutput},
      {"CDDCREQ", vpiInput},
      {"CLKFBIN", vpiInput},
      {"CLKIN1", vpiInput},
      {"CLKIN2", vpiInput},
      {"CLKINSEL", vpiInput},
      {"DADDR", vpiInput},
      {"DCLK", vpiInput},
      {"DEN", vpiInput},
      {"DI", vpiInput},
      {"DWE", vpiInput},
      {"PSCLK", vpiInput},
      {"PSEN", vpiInput},
      {"PSINCDEC", vpiInput},
      {"PWRDWN", vpiInput},
      {"RST", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 35u) << "23.2.2: 35 ports";
  for (size_t i = 0; i < 35u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.20.2: lines 45-106 -- the parameters of the parameter port list other than the
// real ones, with their defaults.
TEST_F(MMCME4ADVTest, Parameters) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "module 'MMCME4_ADV' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"BANDWIDTH", "\"OPTIMIZED\""},
      {"CLKFBOUT_USE_FINE_PS", "\"FALSE\""},
      {"CLKOUT0_USE_FINE_PS", "\"FALSE\""},
      {"CLKOUT1_DIVIDE", "1"},
      {"CLKOUT1_USE_FINE_PS", "\"FALSE\""},
      {"CLKOUT2_DIVIDE", "1"},
      {"CLKOUT2_USE_FINE_PS", "\"FALSE\""},
      {"CLKOUT3_DIVIDE", "1"},
      {"CLKOUT3_USE_FINE_PS", "\"FALSE\""},
      {"CLKOUT4_CASCADE", "\"FALSE\""},
      {"CLKOUT4_DIVIDE", "1"},
      {"CLKOUT4_USE_FINE_PS", "\"FALSE\""},
      {"CLKOUT5_DIVIDE", "1"},
      {"CLKOUT5_USE_FINE_PS", "\"FALSE\""},
      {"CLKOUT6_DIVIDE", "1"},
      {"CLKOUT6_USE_FINE_PS", "\"FALSE\""},
      {"COMPENSATION", "\"AUTO\""},
      {"DIVCLK_DIVIDE", "1"},
      {"IS_CLKFBIN_INVERTED", "1'b0"},
      {"IS_CLKIN1_INVERTED", "1'b0"},
      {"IS_CLKIN2_INVERTED", "1'b0"},
      {"IS_CLKINSEL_INVERTED", "1'b0"},
      {"IS_PSEN_INVERTED", "1'b0"},
      {"IS_PSINCDEC_INVERTED", "1'b0"},
      {"IS_PWRDWN_INVERTED", "1'b0"},
      {"IS_RST_INVERTED", "1'b0"},
      {"SS_EN", "\"FALSE\""},
      {"SS_MODE", "\"CENTER_HIGH\""},
      {"SS_MOD_PERIOD", "10000"},
      {"STARTUP_WAIT", "\"FALSE\""},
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

// 6.20.2: the real parameters of the parameter port list, with their defaults.
TEST_F(MMCME4ADVTest, RealParameters) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "23.2: module 'MMCME4_ADV' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"CLKFBOUT_MULT_F", "5.000"},    {"CLKFBOUT_PHASE", "0.000"},     {"CLKIN1_PERIOD", "0.000"},
      {"CLKIN2_PERIOD", "0.000"},      {"CLKOUT0_DIVIDE_F", "1.000"},   {"CLKOUT0_DUTY_CYCLE", "0.500"},
      {"CLKOUT0_PHASE", "0.000"},      {"CLKOUT1_DUTY_CYCLE", "0.500"}, {"CLKOUT1_PHASE", "0.000"},
      {"CLKOUT2_DUTY_CYCLE", "0.500"}, {"CLKOUT2_PHASE", "0.000"},      {"CLKOUT3_DUTY_CYCLE", "0.500"},
      {"CLKOUT3_PHASE", "0.000"},      {"CLKOUT4_DUTY_CYCLE", "0.500"}, {"CLKOUT4_PHASE", "0.000"},
      {"CLKOUT5_DUTY_CYCLE", "0.500"}, {"CLKOUT5_PHASE", "0.000"},      {"CLKOUT6_DUTY_CYCLE", "0.500"},
      {"CLKOUT6_PHASE", "0.000"},      {"REF_JITTER1", "0.010"},        {"REF_JITTER2", "0.010"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "6.20: the parameter " << e.m_name << " is not declared";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    ASSERT_NE(hldb::getTypespec(parameter), nullptr) << "6.20.2: " << e.m_name << " has no type";
    EXPECT_EQ(hldb::getTypespec(parameter)->getAnyType(), hldb::AnyType::RealTypespec)
        << "6.20.2: " << e.m_name << " is a real";
    EXPECT_EQ(text(parameter->getExpr()), e.m_value) << "6.20.2: the value of " << e.m_name;
  }
}

// 6.20.4, 22.6: XIL_TIMING is not defined, so the parameters of the `ifdef XIL_TIMING region
// of the parameter port list are not compiled and the `ifndef XIL_TIMING region of the body
// declares the frequency limits as real local parameters.
TEST_F(MMCME4ADVTest, FrequencyLimits) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "23.2: module 'MMCME4_ADV' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"CLKIN_FREQ_MAX", "1066.000"}, {"CLKIN_FREQ_MIN", "10.000"},    {"CLKPFD_FREQ_MAX", "550.000"},
      {"CLKPFD_FREQ_MIN", "10.000"},  {"VCOCLK_FREQ_MAX", "1600.000"}, {"VCOCLK_FREQ_MIN", "800.000"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "6.20: the parameter " << e.m_name << " is not declared";
    EXPECT_TRUE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is a local parameter";
    ASSERT_NE(hldb::getTypespec(parameter), nullptr) << "6.20.2: " << e.m_name << " has no type";
    EXPECT_EQ(hldb::getTypespec(parameter)->getAnyType(), hldb::AnyType::RealTypespec)
        << "6.20.2: " << e.m_name << " is a real";
    EXPECT_EQ(text(parameter->getExpr()), e.m_value) << "6.20.2: the value of " << e.m_name;
  }
}

// 22.6: line 47, 'parameter LOC = "UNPLACED",' is in the `ifdef XIL_TIMING region of the
// parameter port list and XIL_TIMING is not defined. The frequency limits declared in the same region
// are local parameters (FrequencyLimits), which shows the `ifndef region was compiled instead.
TEST_F(MMCME4ADVTest, TimingOnlyParameter) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "23.2: module 'MMCME4_ADV' not found";
  ASSERT_NE(hldb::findByName<hldb::Parameter>("CLKIN_FREQ_MAX", module->getParameters()), nullptr)
      << "22.6: the `ifndef XIL_TIMING region declares CLKIN_FREQ_MAX";
  EXPECT_EQ(hldb::findByName<hldb::Parameter>("LOC", module->getParameters()), nullptr)
      << "22.6: LOC is declared only when XIL_TIMING is defined";
}

// 13.3, 13.4: the tasks and functions of the module (none is in an inactive `ifdef region).
TEST_F(MMCME4ADVTest, Subroutines) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "23.2: module 'MMCME4_ADV' not found";
  for (std::string_view name : {"mc_to_attr", "upper_mix_drp", "upper_frac_drp", "upper_drp", "lower_drp", "ht_calc",
                                "attr_to_mc", "check_m_settings", "GetLockDetSettings", "GetMultVal"}) {
    EXPECT_NE(hldb::findByName<hldb::Task>(name, module->getTaskFuncs()), nullptr) << "13.3: the task " << name;
  }
  for (std::string_view name : {"addr_is_valid", "round_frac", "mmcm_divider", "mmcm_phase", "mmcm_calc",
                                "mmcm_frac_calc", "clkout_duty_chk", "para_int_range_chk", "para_real_range_chk"}) {
    EXPECT_NE(hldb::findByName<hldb::Function>(name, module->getTaskFuncs()), nullptr) << "13.4: the function " << name;
  }
}

// 22.5.1, 13.4: line 3488, 'function [`MMCME4_ADV_FIXED_WIDTH:1] round_frac' -- the macro is defined as 32
// a few lines before, so round_frac returns a 32-bit value.
TEST_F(MMCME4ADVTest, MacroWidthOfFunction) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "23.2: module 'MMCME4_ADV' not found";
  const hldb::Function *const function = hldb::findByName<hldb::Function>("round_frac", module->getTaskFuncs());
  ASSERT_NE(function, nullptr) << "13.4: the function round_frac is not declared";
  ASSERT_NE(function->getReturn(), nullptr) << "13.4: round_frac has no return type";
  const hldb::Typespec *const result = function->getReturn()->getActual();
  ASSERT_NE(result, nullptr) << "13.4: the return type of round_frac is not bound";
  EXPECT_EQ(hldb::getBitWidth(result).value_or(0), 32u) << "22.5.1, 13.4: round_frac returns [32:1]";
}

// 13.4, 6.8: line 3593, 'input signed [31:0] phase' of the function mmcm_phase.
TEST_F(MMCME4ADVTest, SignedFunctionArgument) {
  const hldb::Module *const module = getModule("MMCME4_ADV");
  ASSERT_NE(module, nullptr) << "23.2: module 'MMCME4_ADV' not found";
  const hldb::Function *const function = hldb::findByName<hldb::Function>("mmcm_phase", module->getTaskFuncs());
  ASSERT_NE(function, nullptr) << "13.4: the function mmcm_phase is not declared";
  const hldb::IODecl *const phase = hldb::findByName<hldb::IODecl>("phase", function->getIODecls());
  ASSERT_NE(phase, nullptr) << "13.4: mmcm_phase has no argument phase";
  EXPECT_EQ(phase->getDirection(), vpiInput) << "13.4: phase is an input";
  ASSERT_NE(hldb::getTypespec(phase), nullptr) << "13.4: phase has no type";
  EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(phase))) << "6.8: phase is signed";
  EXPECT_EQ(hldb::getBitWidth(phase).value_or(0), 32u) << "6.9.1: phase is 32 bits wide";
}

// 6.20.2: glbl.v lines 23-26, the parameters of glbl.
TEST_F(MMCME4ADVTest, GlblParameters) {
  const hldb::Module *const module = getModule("glbl");
  ASSERT_NE(module, nullptr) << "module 'glbl' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"ROC_WIDTH", "100000"},
      {"TOC_WIDTH", "0"},
      {"GRES_WIDTH", "10000"},
      {"GRES_START", "10000"},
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

// The design is legal: glbl.v and the model compile without errors.
TEST_F(MMCME4ADVTest, CompilesWithoutErrors) {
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
