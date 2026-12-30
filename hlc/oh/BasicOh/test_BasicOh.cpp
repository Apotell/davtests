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

// Tests for tests/oh
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the asynchronous FIFO oh_fifo_async of the OH! library, compiled with the library directory
// stdlib/hdl. Source under test: tests/oh/stdlib/hdl/oh_fifo_async.v and the modules it needs from stdlib/hdl; the
// lines checked are quoted with each test. Checked:
//   - 6.20.2, 23.2.2: the parameters and ports of oh_fifo_async
//   - 23.3.2: its instances, each resolved from the library directory
//   - 23.10.2.2: the parameter overrides of its memory
//   - 23.3.2, 27.5: the ASIC modules named in generate branches and declared nowhere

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

class BasicOhTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BasicOh.hlc"}); }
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

// 6.20.2: stdlib/hdl/oh_fifo_async.v lines 12-20, the constant defaults of the parameters.
TEST_F(BasicOhTest, FifoParameters) {
  const hldb::Module *const module = getModule("oh_fifo_async");
  ASSERT_NE(module, nullptr) << "module 'oh_fifo_async' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"N", "32"},
      {"DEPTH", "32"},
      {"REG", "1"},
      {"SYNCPIPE", "2"},
      {"SYN", "\"TRUE\""},
      {"TYPE", "\"DEFAULT\""},
      {"SHAPE", "\"SQUARE\""},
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

// 23.2.2.2: stdlib/hdl/oh_fifo_async.v lines 23-51, the ports in order.
TEST_F(BasicOhTest, FifoPorts) {
  const hldb::Module *const module = getModule("oh_fifo_async");
  ASSERT_NE(module, nullptr) << "module 'oh_fifo_async' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"nreset", vpiInput},        {"wr_clk", vpiInput},    {"wr_din", vpiInput},
      {"wr_en", vpiInput},         {"wr_full", vpiOutput},  {"wr_almost_full", vpiOutput},
      {"wr_prog_full", vpiOutput}, {"wr_count", vpiOutput}, {"rd_clk", vpiInput},
      {"rd_dout", vpiOutput},      {"rd_en", vpiInput},     {"rd_empty", vpiOutput},
      {"rd_count", vpiOutput},     {"bist_en", vpiInput},   {"bist_we", vpiInput},
      {"bist_wem", vpiInput},      {"bist_addr", vpiInput}, {"bist_din", vpiInput},
      {"bist_dout", vpiInput},     {"shutdown", vpiInput},  {"vss", vpiInput},
      {"vdd", vpiInput},           {"vddio", vpiInput},     {"memconfig", vpiInput},
      {"memrepair", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 25u) << "23.2.2: 25 ports";
  for (size_t i = 0; i < 25u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.3.2: stdlib/hdl/oh_fifo_async.v lines 72-81, 114-132 and 157-162. The modules are not on the command
// line: each is found in stdlib/hdl, the library directory libs.cmd gives with -y, in the file named after
// it with the extension .v (+libext+.v).
TEST_F(BasicOhTest, FifoInstances) {
  const hldb::Module *const module = getModule("oh_fifo_async");
  ASSERT_NE(module, nullptr) << "module 'oh_fifo_async' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"wr_rsync", "oh_rsync"},       {"rd_rsync", "oh_rsync"},         {"wr_bin2gray", "oh_bin2gray"},
      {"rd_bin2gray", "oh_bin2gray"}, {"oh_memory_dp", "oh_memory_dp"},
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

// 23.10.2.2: stdlib/hdl/oh_fifo_async.v lines 157-162, 'oh_memory_dp #(.N(N),
// .DEPTH(DEPTH), .REG(REG), .SYN(SYN), .SHAPE(SHAPE)) oh_memory_dp'.
TEST_F(BasicOhTest, MemoryOverrides) {
  const hldb::Module *const module = getModule("oh_fifo_async");
  ASSERT_NE(module, nullptr) << "23.2: module 'oh_fifo_async' not found";
  const hldb::RefInstance *const instance =
      hldb::findByName<hldb::RefInstance>("oh_memory_dp", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'oh_memory_dp' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'oh_memory_dp' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("oh_memory_dp"))
      << "23.3.2: oh_memory_dp is an instance of oh_memory_dp";
  EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module oh_memory_dp is defined";
  const hldb::ParamAssignCollection *const assigns = overrides(instance);
  ASSERT_NE(assigns, nullptr) << "23.10.2.2: oh_memory_dp has no parameter override";
  ASSERT_EQ(assigns->size(), 5u) << "23.10.2.2: oh_memory_dp overrides 5 parameters";
  {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "N") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: oh_memory_dp overrides N";
    EXPECT_EQ(text(found->getRhs()), std::string_view("N")) << "23.10.2.2: .N(N)";
  }
  {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "DEPTH") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: oh_memory_dp overrides DEPTH";
    EXPECT_EQ(text(found->getRhs()), std::string_view("DEPTH")) << "23.10.2.2: .DEPTH(DEPTH)";
  }
  {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "REG") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: oh_memory_dp overrides REG";
    EXPECT_EQ(text(found->getRhs()), std::string_view("REG")) << "23.10.2.2: .REG(REG)";
  }
  {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "SYN") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: oh_memory_dp overrides SYN";
    EXPECT_EQ(text(found->getRhs()), std::string_view("SYN")) << "23.10.2.2: .SYN(SYN)";
  }
  {
    const hldb::ParamAssign *found = nullptr;
    for (const hldb::ParamAssign *const assign : *assigns) {
      if (text(assign->getLhs()) == "SHAPE") found = assign;
    }
    ASSERT_NE(found, nullptr) << "23.10.2.2: oh_memory_dp overrides SHAPE";
    EXPECT_EQ(text(found->getRhs()), std::string_view("SHAPE")) << "23.10.2.2: .SHAPE(SHAPE)";
  }
}

// stdlib/hdl/oh_rsync.v:32, oh_dsync.v:35 and oh_memory_dp.v:71 instantiate
// asic_rsync, asic_dsync and asic_memory_dp in the else branch of 'if (SYN == "TRUE")'
// (the ASIC implementation). No asic_ module is in stdlib/hdl.
// 27.5, 23.3.2: an unelaborated design holds every generate branch, so a module named in a branch that is never
// selected is still looked up; it is declared nowhere in the compiled files and is reported. In an elaborated design
// only the selected branches are instantiated, and these reports are not expected.
TEST_F(BasicOhTest, UndefinedModulesInGenerateBranchesAreReported) {
  if (m_design->getElaborated())
    GTEST_SKIP() << "the design is elaborated; only selected branches remain. Fix pending.";
  struct Expected {
    std::string_view m_name;
    std::string_view m_file;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"asic_rsync", "oh_rsync.v", 32, 5},
      {"asic_dsync", "oh_dsync.v", 35, 5},
      {"asic_memory_dp", "oh_memory_dp.v", 71, 3},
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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
