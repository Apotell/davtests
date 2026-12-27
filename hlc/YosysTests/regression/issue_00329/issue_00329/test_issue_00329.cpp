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

// Tests for tests/YosysTests/regression/issue_00329
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a module that reads names it never declares.
// Source under test: tests/YosysTests/regression/issue_00329/top.v (84 lines); the lines checked are quoted
// with each test.
// (The original flow reads top.v alone with Yosys and checks the Verilog it writes back; top.v is compiled
// alone here, as it is read there.)
// (init_hb_addr_ff is also used at line 33, in the else branch, which ADDR_COMP = 0 does not select (27.5);
// only the uses in the design are checked.)
// Checked:
//   - 6.20.2: the parameters of hb_exp and their defaults
//   - 23.2.2.2, 6.7: the inputs and wires of hb_exp, with their widths
//   - 27.5: the conditional generate construct and the assignment in each branch
//   - 10.3.2: the continuous assignment with a replication
//   - 13.4: the functions addr_dec and addr_dec_comp, their arguments, and the body of addr_dec
//   - 6.10: the undeclared names init_hb_addr_ff (line 30) and init_exp_rq_ff (line 37) are reported

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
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
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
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
#include <hldb/typespec.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace hlc {

class YosysTestsIssue00329Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00329.hlc"}); }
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

// 6.20.2, 23.2.3: top.v lines 2-15, '#(parameter HRQW=32, HRSW=32, RSTRT=0, REND=7, ADDRW = 3, ...,
// ADDR_COMP = 0, BASE_ADDR_VEC = 0, ADDR_MASK_VEC = 0, DFF_SAMPLES = 1)'
TEST_F(YosysTestsIssue00329Test, HbExpParameters) {
  const hldb::Module *const module = getModule("hb_exp");
  ASSERT_NE(module, nullptr) << "module 'hb_exp' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"HRQW", "32"},     {"HRSW", "32"},         {"RSTRT", "0"},         {"REND", "7"},        {"ADDRW", "3"},
      {"ADDR_COMP", "0"}, {"BASE_ADDR_VEC", "0"}, {"ADDR_MASK_VEC", "0"}, {"DFF_SAMPLES", "1"},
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

// 6.20.2: top.v line 8, 'NTGT=REND-RSTRT+1' -- a default computed from the parameters before it
TEST_F(YosysTestsIssue00329Test, HbExpParameterNtgt) {
  const hldb::Module *const module = getModule("hb_exp");
  ASSERT_NE(module, nullptr) << "23.2: module 'hb_exp' not found";
  const hldb::Parameter *const ntgt = hldb::findByName<hldb::Parameter>("NTGT", module->getParameters());
  ASSERT_NE(ntgt, nullptr) << "6.20.2: parameter 'NTGT' not found";
  EXPECT_FALSE(ntgt->getLocalParam()) << "6.20.4: NTGT is declared in the parameter port list";
  EXPECT_EQ(text(ntgt->getExpr()), std::string_view("((REND - RSTRT) + 1)")) << "6.20.2: NTGT=REND-RSTRT+1";
}

// 23.2.2.2: top.v lines 17-24, 'input clk, input areset_n, input init_exp_rq, ...,
// input [NTGT*HRSW-1:0] tgt_exp_data'
TEST_F(YosysTestsIssue00329Test, HbExpPorts) {
  const hldb::Module *const module = getModule("hb_exp");
  ASSERT_NE(module, nullptr) << "module 'hb_exp' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},           {"areset_n", vpiInput},    {"init_exp_rq", vpiInput}, {"init_exp_addr", vpiInput},
      {"init_exp_data", vpiInput}, {"tgt_exp_ack", vpiInput}, {"tgt_exp_err", vpiInput}, {"tgt_exp_data", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 8u) << "23.2.2: 8 ports";
  for (size_t i = 0; i < 8u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.7, 23.2.2.2: top.v lines 17-27 -- the inputs and wires, their widths computed from the
// parameter defaults (ADDRW = 3, HRQW = 32, NTGT = 8, NTGT*HRSW = 256).
TEST_F(YosysTestsIssue00329Test, HbExpNets) {
  const hldb::Module *const module = getModule("hb_exp");
  ASSERT_NE(module, nullptr) << "module 'hb_exp' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("clk", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'clk' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: clk is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: clk is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("clk", module->getVariables()), nullptr)
        << "6.5: clk is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("areset_n", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'areset_n' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: areset_n is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: areset_n is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("areset_n", module->getVariables()), nullptr)
        << "6.5: areset_n is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("init_exp_rq", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'init_exp_rq' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: init_exp_rq is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: init_exp_rq is 1 bit wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("init_exp_rq", module->getVariables()), nullptr)
        << "6.5: init_exp_rq is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("init_exp_addr", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'init_exp_addr' not found";
    EXPECT_EQ(net->getNetType(), vpiWire)
        << "6.7, 22.8: init_exp_addr is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 3u) << "6.9.1: init_exp_addr is 3 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("init_exp_addr", module->getVariables()), nullptr)
        << "6.5: init_exp_addr is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("init_exp_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'init_exp_data' not found";
    EXPECT_EQ(net->getNetType(), vpiWire)
        << "6.7, 22.8: init_exp_data is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 32u) << "6.9.1: init_exp_data is 32 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("init_exp_data", module->getVariables()), nullptr)
        << "6.5: init_exp_data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("tgt_exp_ack", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'tgt_exp_ack' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: tgt_exp_ack is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: tgt_exp_ack is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("tgt_exp_ack", module->getVariables()), nullptr)
        << "6.5: tgt_exp_ack is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("tgt_exp_err", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'tgt_exp_err' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: tgt_exp_err is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: tgt_exp_err is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("tgt_exp_err", module->getVariables()), nullptr)
        << "6.5: tgt_exp_err is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("tgt_exp_data", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'tgt_exp_data' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: tgt_exp_data is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 256u) << "6.9.1: tgt_exp_data is 256 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("tgt_exp_data", module->getVariables()), nullptr)
        << "6.5: tgt_exp_data is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("exp_tgt_rq_samp_int", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'exp_tgt_rq_samp_int' not found";
    EXPECT_EQ(net->getNetType(), vpiWire)
        << "6.7, 22.8: exp_tgt_rq_samp_int is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: exp_tgt_rq_samp_int is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("exp_tgt_rq_samp_int", module->getVariables()), nullptr)
        << "6.5: exp_tgt_rq_samp_int is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("tgt_sel", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'tgt_sel' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << "6.7, 22.8: tgt_sel is a wire (declared so, or the default net type)";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: tgt_sel is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("tgt_sel", module->getVariables()), nullptr)
        << "6.5: tgt_sel is a net, not a variable";
  }
}

// 27.5: top.v lines 28-35, 'if(ADDR_COMP==0) begin: GEN_IND_TREE assign tgt_sel = addr_dec(init_hb_addr_ff);
// end else begin: GEN_REG_TREE assign tgt_sel = addr_dec_comp(init_hb_addr_ff,BASE_ADDR_VEC,ADDR_MASK_VEC); end'
TEST_F(YosysTestsIssue00329Test, HbExpGenerateIf) {
  const hldb::Module *const module = getModule("hb_exp");
  ASSERT_NE(module, nullptr) << "23.2: module 'hb_exp' not found";
  ASSERT_NE(module->getGenStmts(), nullptr) << "27.3: hb_exp has no generate region";
  ASSERT_EQ(module->getGenStmts()->size(), 1u) << "27.3: hb_exp has one generate region";
  const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(module->getGenStmts()->at(0));
  ASSERT_NE(region, nullptr) << "27.3: 'generate ... endgenerate' is a generate region";
  ASSERT_NE(region->getStmts(), nullptr) << "27.3: the generate region is empty";
  ASSERT_EQ(region->getStmts()->size(), 1u) << "27.3: the region holds one conditional generate construct";
  const hldb::GenIfElse *const branch = any_cast<hldb::GenIfElse>(region->getStmts()->at(0));
  ASSERT_NE(branch, nullptr) << "27.5: 'if (...) ... else ...' is a conditional generate construct with an else";
  EXPECT_EQ(text(branch->getCondition()), std::string_view("(ADDR_COMP == 0)")) << "27.5: the condition";
  const hldb::GenBlock *const then = branch->getStmt<hldb::GenBlock>();
  const hldb::GenBlock *const other = branch->getElseStmt<hldb::GenBlock>();
  ASSERT_NE(then, nullptr) << "27.5: the if branch is a generate block";
  ASSERT_NE(other, nullptr) << "27.5: the else branch is a generate block";
  EXPECT_EQ(then->getName(), std::string_view("GEN_IND_TREE")) << "27.5: 'begin: GEN_IND_TREE'";
  EXPECT_EQ(other->getName(), std::string_view("GEN_REG_TREE")) << "27.5: 'begin: GEN_REG_TREE'";
  ASSERT_NE(then->getContAssigns(), nullptr) << "10.3.2: GEN_IND_TREE has no continuous assignment";
  ASSERT_EQ(then->getContAssigns()->size(), 1u) << "10.3.2: GEN_IND_TREE has one continuous assignment";
  EXPECT_EQ(text(then->getContAssigns()->at(0)->getLhs()) + " = " + text(then->getContAssigns()->at(0)->getRhs()),
            std::string_view("tgt_sel = addr_dec(init_hb_addr_ff)"))
      << "10.3.2: 'assign tgt_sel = addr_dec(init_hb_addr_ff);'";
  ASSERT_NE(other->getContAssigns(), nullptr) << "10.3.2: GEN_REG_TREE has no continuous assignment";
  ASSERT_EQ(other->getContAssigns()->size(), 1u) << "10.3.2: GEN_REG_TREE has one continuous assignment";
  EXPECT_EQ(text(other->getContAssigns()->at(0)->getLhs()) + " = " + text(other->getContAssigns()->at(0)->getRhs()),
            std::string_view("tgt_sel = addr_dec_comp(init_hb_addr_ff, BASE_ADDR_VEC, ADDR_MASK_VEC)"))
      << "10.3.2: 'assign tgt_sel = addr_dec_comp(init_hb_addr_ff,BASE_ADDR_VEC,ADDR_MASK_VEC);'";
}

// 10.3.2, 11.4.12.1: top.v line 37, 'assign exp_tgt_rq_samp_int = {NTGT{init_exp_rq_ff}} & tgt_sel;'
TEST_F(YosysTestsIssue00329Test, HbExpContinuousAssignment) {
  const hldb::Module *const module = getModule("hb_exp");
  ASSERT_NE(module, nullptr) << "23.2: module 'hb_exp' not found";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3.2: hb_exp has no continuous assignment";
  std::vector<std::string> found;
  for (const hldb::ContAssign *const assign : *module->getContAssigns()) {
    found.emplace_back(text(assign->getLhs()) + " = " + text(assign->getRhs()));
  }
  std::sort(found.begin(), found.end());
  const std::vector<std::string> expected = {
      "exp_tgt_rq_samp_int = ({NTGT{init_exp_rq_ff}} & tgt_sel)",
  };
  EXPECT_EQ(found, expected) << "10.3.2: the continuous assignments of hb_exp, each 'target = value'";
}

// 13.4: top.v lines 45-57 and 60-81, 'function [NTGT-1:0] addr_dec(input [ADDRW-1:0] f_addr);' and
// 'function [NTGT-1:0] addr_dec_comp(input [ADDRW-1:0] f_addr,input [NTGT*ADDRW-1:0] base_addr_in,input
// [NTGT*ADDRW-1:0] mask_in);' -- their arguments and the body of addr_dec
TEST_F(YosysTestsIssue00329Test, HbExpFunctions) {
  const hldb::Module *const module = getModule("hb_exp");
  ASSERT_NE(module, nullptr) << "23.2: module 'hb_exp' not found";
  struct Expected {
    std::string_view m_function;
    std::vector<std::string_view> m_arguments;
  };
  const Expected expected[] = {
      {"addr_dec", {"f_addr"}},
      {"addr_dec_comp", {"f_addr", "base_addr_in", "mask_in"}},
  };
  for (const Expected &e : expected) {
    const hldb::Function *const function = hldb::findByName<hldb::Function>(e.m_function, module->getTaskFuncs());
    ASSERT_NE(function, nullptr) << "13.4: function '" << e.m_function << "' not found";
    ASSERT_NE(function->getIODecls(), nullptr) << "13.4: " << e.m_function << " has no argument";
    ASSERT_EQ(function->getIODecls()->size(), e.m_arguments.size()) << "13.4: the arguments of " << e.m_function;
    for (size_t i = 0; i < e.m_arguments.size(); ++i) {
      EXPECT_EQ(function->getIODecls()->at(i)->getName(), e.m_arguments[i]) << "13.4: argument " << i;
      EXPECT_EQ(function->getIODecls()->at(i)->getDirection(), vpiInput)
          << "13.4: " << e.m_arguments[i] << " is an input";
    }
  }
  const hldb::Function *const decode = hldb::findByName<hldb::Function>("addr_dec", module->getTaskFuncs());
  ASSERT_NE(decode, nullptr) << "13.4: function 'addr_dec' not found";
  EXPECT_EQ(stmt(decode->getStmt()),
            std::string_view("begin tgt_tmp = {NTGT{1'b0}}; for (i_tgt = RSTRT; i_tgt <= REND; i_tgt = (i_tgt + 1)) "
                             "begin if (f_addr == i_tgt) begin tgt_tmp[i_tgt] = 1'b1; end end addr_dec = tgt_tmp; end"))
      << "13.4.1: top.v lines 48-56, the body of addr_dec";
}

// 6.10: top.v lines 30 and 37 -- init_hb_addr_ff and init_exp_rq_ff are used in expressions but never
// declared; an undeclared name in an expression is an error (implicit nets are only made for port
// connections and the left-hand sides of continuous assignments).
TEST_F(YosysTestsIssue00329Test, ReportsCompUndefinedVariable) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"init_hb_addr_ff", 30, 31},
      {"init_exp_rq_ff", 37, 36},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::CompUndefinedVariable, e.m_name, e.m_line, e.m_column), nullptr)
        << "6.10: " << e.m_name << " at line " << e.m_line << " is not declared";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
