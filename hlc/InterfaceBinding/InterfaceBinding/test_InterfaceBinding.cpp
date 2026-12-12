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

// Tests for tests/InterfaceBinding/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - ADD_SUB: inputs clk, a0 [7:0], b0 [7:0], doAdd0 are nets; 'output reg [8:0] result0' is a
//     variable (23.2.2.3); end label ADD_SUB
//   - ADD_SUB's always @(posedge clk) (9.4.2) holds if (doAdd0) result0 <= a0 + b0; else
//     result0 <= a0 - b0 (nonblocking, 10.4.2)
//   - add_sub_if: 'input bit clk' (line 20) is an error: an input port without a port kind is a wire
//     net (23.2.2.3), and a net's data type must be 4-state (6.7.1); bit is 2-state
//   - add_sub_if: clocking block cb @(posedge clk) (14.3) with outputs a, b, doAdd and input result;
//     end label add_sub_if
//   - 'bind ADD_SUB add_sub_if add_sub_if0(...)' is a bind directive in the compilation unit (23.11):
//     target scope ADD_SUB, bound instance add_sub_if0 of add_sub_if
//   - The bind connections .clk(clk), .a(a0), .b(b0), .doAdd(doAdd0), .result(result0) resolve in the
//     target scope, so they name ADD_SUB's ports (23.11)
//   - 'bind TGT chk chk0(...)' written inside module binder: .x(d) names TGT's port d, and .w(UNIT_W)
//     names the compilation-unit parameter UNIT_W, which TGT sees (3.12.1), not binder's own localparam
//     UNIT_W, which is visible only where the directive is written (23.11)
// Not checked:
//   - Default clocking / skews of cb (none are given)
//   - Elaborated instance add_sub_if0 inside each ADD_SUB instance
//
// Source under test (line numbers match the .sv file):
//    1  module ADD_SUB(
//    2    input            clk,
//    3    input [7:0]      a0,
//    4    input [7:0]      b0,
//    5    input            doAdd0,
//    6    output reg [8:0] result0
//    7  );
//    8
//    9    always @ (posedge clk)
//   10      begin
//   11        if (doAdd0)
//   12          result0 <= a0 + b0;
//   13        else
//   14          result0 <= a0 - b0;
//   15      end
//   16
//   17  endmodule: ADD_SUB
//   18
//   19  interface add_sub_if(
//   20    input bit clk,
//   21    input [7:0] a,
//   22    input [7:0] b,
//   23    input       doAdd,
//   24    input [8:0] result
//   25  );
//   26
//   27    clocking cb @(posedge clk);
//   28      output    a;
//   29      output    b;
//   30      output    doAdd;
//   31      input     result;
//   32    endclocking
//   33
//   34  endinterface: add_sub_if
//   35
//   36  bind ADD_SUB add_sub_if add_sub_if0(
//   37    .clk(clk),
//   38    .a(a0),
//   39    .b(b0),
//   40    .doAdd(doAdd0),
//   41    .result(result0)
//   42  );
//   43
//   44  parameter logic [7:0] UNIT_W = 8'd8;
//   45
//   46  module TGT(input logic [7:0] d);
//   47  endmodule: TGT
//   48
//   49  interface chk(input logic [7:0] x, input logic [7:0] w);
//   50  endinterface: chk
//   51
//   52  module binder;
//   53    localparam logic [7:0] UNIT_W = 8'd4;
//   54    bind TGT chk chk0(.x(d), .w(UNIT_W));
//   55  endmodule: binder

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bind_directive.h>
#include <hldb/bit_select.h>
#include <hldb/clocking_block.h>
#include <hldb/clocking_io_decl.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/event_control.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/if_else.h>
#include <hldb/indexed_part_select.h>
#include <hldb/indexed_range.h>
#include <hldb/int_typespec.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ports.h>
#include <hldb/process_stmt.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/tf_call.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class InterfaceBindingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "InterfaceBinding.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Package *getPackage(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Net *getNet(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Net>(name, hldb::getNets(scope));
  }

  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }

  static const hldb::Parameter *getParam(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Parameter>(name, hldb::getParameters(scope));
  }

  static const hldb::Typedef *getTypedef(const hldb::Scope *scope, std::string_view name) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::Typedef>(name, scope->getTypedefs());
  }

  // The type a reference to a type is bound to.
  static const hldb::Typespec *getTypeOf(const hldb::RefTypespec *ref) {
    return (ref == nullptr) ? nullptr : ref->getActual();
  }

  // The type a typedef gives a name to.
  static const hldb::Typespec *getAliased(const hldb::Typedef *td) {
    return (td == nullptr) ? nullptr : getTypeOf(td->getAlias());
  }

  static const hldb::Enum *getEnum(const hldb::Typedef *td) {
    const hldb::EnumTypespec *const et = any_cast<hldb::EnumTypespec>(getAliased(td));
    return (et == nullptr) ? nullptr : et->getEnum();
  }

  static const hldb::Struct *getStruct(const hldb::Typedef *td) {
    const hldb::StructTypespec *const st = any_cast<hldb::StructTypespec>(getAliased(td));
    return (st == nullptr) ? nullptr : st->getStruct();
  }

  static const hldb::EnumConst *getEnumConst(const hldb::Enum *en, std::string_view name) {
    return (en == nullptr) ? nullptr : hldb::findByName<hldb::EnumConst>(name, en->getEnumConsts());
  }

  // Strips selects and returns what the innermost reference is bound to.
  static const hldb::Any *getRootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return expr;
    }
    return nullptr;
  }

  // Operand 'index' of an operation (operand order is fixed by the operator).
  static const hldb::Any *getOperand(const hldb::Any *expr, size_t index) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    if ((op == nullptr) || (op->getOperands() == nullptr) || (index >= op->getOperands()->size())) return nullptr;
    return op->getOperands()->at(index);
  }

  // Argument 'index' of a task, function or system function call (argument order is significant).
  static const hldb::Any *getCallArg(const hldb::Any *call, size_t index) {
    const hldb::TFCall *const tf = any_cast<hldb::TFCall>(call);
    if ((tf == nullptr) || (tf->getArguments() == nullptr) || (index >= tf->getArguments()->size())) return nullptr;
    return tf->getArguments()->at(index)->getHighConn();
  }

  // An operation with the given operator.
  static const hldb::Operation *getOperation(const hldb::Any *expr, int opType) {
    const hldb::Operation *const op = any_cast<hldb::Operation>(expr);
    return ((op != nullptr) && (op->getOpType() == opType)) ? op : nullptr;
  }

  static void expectConstant(const hldb::Any *expr, std::string_view text, std::string_view what) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(expr);
    ASSERT_NE(c, nullptr) << what << ": expected the literal " << text;
    EXPECT_EQ(c->getDecompile(), text) << what;
  }

  // A logic typespec with one packed range [left:right] written as literals; no range when left is empty.
  static void expectLogic(const hldb::Typespec *ts, std::string_view left, std::string_view right,
                          std::string_view what) {
    const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(ts);
    ASSERT_NE(lt, nullptr) << what << " should be logic";
    if (left.empty()) {
      EXPECT_TRUE((lt->getRanges() == nullptr) || lt->getRanges()->empty()) << what << " is 1 bit";
      return;
    }
    ASSERT_NE(lt->getRanges(), nullptr) << what;
    ASSERT_EQ(lt->getRanges()->size(), 1u) << what;
    expectConstant(lt->getRanges()->at(0)->getLeftExpr(), left, what);
    expectConstant(lt->getRanges()->at(0)->getRightExpr(), right, what);
  }

  // The int typespec of 'int' (signed) or 'int unsigned'.
  static void expectInt(const hldb::Typespec *ts, bool isSigned, std::string_view what) {
    const hldb::IntTypespec *const it = any_cast<hldb::IntTypespec>(ts);
    ASSERT_NE(it, nullptr) << what << " should be int";
    EXPECT_EQ(it->getSigned(), isSigned) << what;
  }

  // The statements of a begin-end block or a generate region; for a generate block, its nested generate
  // constructs (vpiGenStmt; IEEE 1800-2023 Sec 37.85 lists its other items by kind).
  static const hldb::AnyCollection *getBlockItems(const hldb::Any *block) {
    if (const hldb::Begin *const b = any_cast<hldb::Begin>(block)) return b->getStmts();
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) return g->getGenStmts();
    if (const hldb::GenRegion *const r = any_cast<hldb::GenRegion>(block)) return r->getStmts();
    return nullptr;
  }

  // Every generate statement of type T among 'items', looking through generate regions.
  template <typename T>
  static std::vector<const T *> findGenerates(const hldb::AnyCollection *items) {
    std::vector<const T *> out;
    if (items == nullptr) return out;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) {
        out.emplace_back(t);
      } else if (item->getAnyType() == hldb::AnyType::GenRegion) {
        for (const T *const t : findGenerates<T>(getBlockItems(item))) out.emplace_back(t);
      }
    }
    return out;
  }

  // Every instance found in 'item', including nested blocks and generate constructs.
  static void collectInstances(const hldb::Any *item, std::vector<const hldb::RefInstance *> *out) {
    if (item == nullptr) return;
    if (const hldb::RefInstance *const ri = any_cast<hldb::RefInstance>(item)) {
      out->emplace_back(ri);
      return;
    }
    if (const hldb::GenIfElse *const g = any_cast<hldb::GenIfElse>(item)) {
      collectInstances(g->getStmt(), out);
      collectInstances(g->getElseStmt(), out);
      return;
    }
    if (const hldb::GenIf *const g = any_cast<hldb::GenIf>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(item)) {
      if (g->getRefInstances() != nullptr) {
        for (const hldb::RefInstance *const ri : *g->getRefInstances()) out->emplace_back(ri);
      }
    }
    if (const hldb::AnyCollection *const items = getBlockItems(item)) {
      for (const hldb::Any *const i : *items) collectInstances(i, out);
    }
  }

  // Name of the module an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return {};
    return hldb::getDefName(inst->getTypespec()->getActual());
  }

  // The import declaration of 'pkg' in a scope (26.3): item is the imported name, or "*" for a wildcard.
  static const hldb::PackageImport *getImport(const hldb::Scope *scope, std::string_view pkg) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::PackageImport>(pkg, scope->getPackageImports());
  }

  static const hldb::Interface *getInterface(std::string_view name) {
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }

  static const hldb::Port *getPort(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Port>(name, hldb::getPorts(scope));
  }

  static const hldb::Modport *getModport(const hldb::Interface *itf, std::string_view name) {
    return (itf == nullptr) ? nullptr : hldb::findByName<hldb::Modport>(name, itf->getModports());
  }

  template <typename T>
  static const hldb::RefInstance *getRefInst(const T *scope, std::string_view name) {
    return (scope == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, scope->getRefInstances());
  }

  // The parameter value assignment 'name' of an instance (23.10).
  static const hldb::ParamAssign *getParamAssign(const hldb::RefInstance *inst, std::string_view name) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return nullptr;
    return hldb::findByName<hldb::ParamAssign>(name, hldb::getParamAssigns(inst->getTypespec()->getActual()));
  }

  // The continuous assignment number 'index' of a module or interface.
  template <typename T>
  static const hldb::ContAssign *getContAssign(const T *scope, size_t index) {
    if ((scope == nullptr) || (scope->getContAssigns() == nullptr) || (index >= scope->getContAssigns()->size())) {
      return nullptr;
    }
    return scope->getContAssigns()->at(index);
  }

  // The continuous assignments directly inside a generate block.
  static std::vector<const hldb::ContAssign *> getBlockAssigns(const hldb::Any *block) {
    std::vector<const hldb::ContAssign *> out;
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) {
      if (g->getContAssigns() != nullptr) {
        for (const hldb::ContAssign *const ca : *g->getContAssigns()) out.emplace_back(ca);
      }
      return out;
    }
    if (const hldb::AnyCollection *const items = getBlockItems(block)) {
      for (const hldb::Any *const item : *items) {
        if (const hldb::ContAssign *const ca = any_cast<hldb::ContAssign>(item)) out.emplace_back(ca);
      }
    }
    return out;
  }

  // A bit-select whose prefix names 'target', with the result's index expression.
  static const hldb::BitSelect *getBitSelectOf(const hldb::Any *expr, const hldb::Any *target) {
    const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(expr);
    if ((bs == nullptr) || (getRootActual(bs) != target)) return nullptr;
    return bs;
  }

  // An indexed part-select whose prefix names 'target' and whose direction is 'kind' (vpiPosIndexed or
  // vpiNegIndexed).
  static const hldb::IndexedRange *getIndexedRangeOf(const hldb::Any *expr, const hldb::Any *target, int kind) {
    const hldb::IndexedPartSelect *const ps = any_cast<hldb::IndexedPartSelect>(expr);
    if ((ps == nullptr) || (ps->getRange() == nullptr)) return nullptr;
    if ((target != nullptr) && (getRootActual(ps) != target)) return nullptr;
    if (ps->getRange()->getIndexedPartSelectType() != kind) return nullptr;
    return ps->getRange();
  }

  // Numeric value of an integer literal.
  static bool getUnsignedValue(const hldb::Any *expr, uint64_t *value) {
    const hldb::Constant *const c = any_cast<hldb::Constant>(expr);
    if ((c == nullptr) || c->getValue().empty()) return false;
    int base = 10;
    switch (c->getConstType()) {
      case vpiBinaryConst: base = 2; break;
      case vpiOctConst: base = 8; break;
      case vpiHexConst: base = 16; break;
      case vpiDecConst:
      case vpiIntConst:
      case vpiUIntConst: base = 10; break;
      default: return false;
    }
    const std::string text(c->getValue());
    if (text.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return false;
    *value = std::stoull(text, nullptr, base);
    return true;
  }

  // True when an error (fatal, syntax or error severity) is reported at source line 'line'. Used only where
  // HLC has no specific event for the rule the line breaks.
  static bool errorOnLine(uint32_t line) {
    const std::string at = ":" + std::to_string(line) + ":";
    for (const hldb::Event &e : m_session->getEventListener()->getEvents()) {
      const hldb::EventDefinition *const def = e.getDefinition();
      if ((def == nullptr) || (def->m_severity > hldb::EventSeverity::Error)) continue;
      const std::vector<std::string> text = hldb::renderEvent(e);
      if (!text.empty() && (text.front().find(at) != std::string::npos)) return true;
    }
    return false;
  }
};

// module ADD_SUB( input clk, input [7:0] a0, b0, input doAdd0, output reg [8:0] result0 );
TEST_F(InterfaceBindingTest, ModulePorts) {
  const hldb::Module *const m = getModule("ADD_SUB");
  ASSERT_NE(m, nullptr) << "ADD_SUB";
  EXPECT_EQ(m->getEndLabel(), std::string_view("ADD_SUB")) << "end label";
  const std::pair<const char *, const char *> inputs[] = {{"clk", ""}, {"a0", "7"}, {"b0", "7"}, {"doAdd0", ""}};
  for (const std::pair<const char *, const char *> &in : inputs) {
    const hldb::Port *const p = getPort(m, in.first);
    ASSERT_NE(p, nullptr) << in.first;
    EXPECT_EQ(p->getDirection(), vpiInput) << in.first;
    const hldb::Net *const n = getNet(m, in.first);
    ASSERT_NE(n, nullptr) << in.first << " is a net";
    expectLogic(getTypeOf(n->getTypespec()), in.second, *in.second ? "0" : "", in.first);
  }
  const hldb::Port *const r = getPort(m, "result0");
  ASSERT_NE(r, nullptr);
  EXPECT_EQ(r->getDirection(), vpiOutput);
  const hldb::Variable *const v = getVar(m, "result0");
  ASSERT_NE(v, nullptr) << "output reg is a variable";
  expectLogic(getTypeOf(v->getTypespec()), "8", "0", "result0");
}

// always @ (posedge clk) begin if (doAdd0) result0 <= a0 + b0; else result0 <= a0 - b0; end
TEST_F(InterfaceBindingTest, AlwaysWithEdgeControl) {
  const hldb::Module *const m = getModule("ADD_SUB");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 1u);
  const hldb::Process *const proc = m->getProcesses()->at(0);
  EXPECT_EQ(proc->getAnyType(), hldb::AnyType::Always);
  const hldb::EventControl *const ec = any_cast<hldb::EventControl>(proc->getStmt());
  ASSERT_NE(ec, nullptr) << "@(...)";
  const hldb::Operation *const edge = getOperation(ec->getCondition(), vpiPosedgeOp);
  ASSERT_NE(edge, nullptr) << "posedge";
  EXPECT_EQ(getRootActual(getOperand(edge, 0)), getNet(m, "clk"));
  const hldb::AnyCollection *const stmts = getBlockItems(ec->getStmt());
  ASSERT_NE(stmts, nullptr) << "begin-end";
  ASSERT_EQ(stmts->size(), 1u);
  const hldb::IfElse *const ie = any_cast<hldb::IfElse>(stmts->at(0));
  ASSERT_NE(ie, nullptr) << "if-else";
  EXPECT_EQ(getRootActual(ie->getCondition()), getNet(m, "doAdd0"));
  const std::pair<const hldb::Any *, int> arms[] = {{ie->getStmt(), vpiAddOp}, {ie->getElseStmt(), vpiSubOp}};
  for (const std::pair<const hldb::Any *, int> &arm : arms) {
    const hldb::Assignment *const as = any_cast<hldb::Assignment>(arm.first);
    ASSERT_NE(as, nullptr) << "assignment";
    EXPECT_FALSE(as->getBlocking()) << "nonblocking <=";
    EXPECT_EQ(getRootActual(as->getLhs()), getVar(m, "result0"));
    const hldb::Operation *const op = getOperation(as->getRhs(), arm.second);
    ASSERT_NE(op, nullptr) << "a0 +/- b0";
    EXPECT_EQ(getRootActual(getOperand(op, 0)), getNet(m, "a0"));
    EXPECT_EQ(getRootActual(getOperand(op, 1)), getNet(m, "b0"));
  }
}

// input bit clk (line 20) -- a wire net cannot have the 2-state type bit.
TEST_F(InterfaceBindingTest, BitInputPortIsError) {
  EXPECT_NE(findEvent(EventType::CompIllegalNetDataType, "clk", 20), nullptr) << "input bit clk";
}

// clocking cb @(posedge clk); output a; output b; output doAdd; input result; endclocking
TEST_F(InterfaceBindingTest, ClockingBlock) {
  const hldb::Interface *const itf = getInterface("add_sub_if");
  ASSERT_NE(itf, nullptr) << "add_sub_if";
  EXPECT_EQ(itf->getEndLabel(), std::string_view("add_sub_if")) << "end label";
  ASSERT_NE(itf->getClockingBlocks(), nullptr);
  ASSERT_EQ(itf->getClockingBlocks()->size(), 1u);
  const hldb::ClockingBlock *const cb = itf->getClockingBlocks()->at(0);
  EXPECT_EQ(cb->getName(), std::string_view("cb"));
  ASSERT_NE(cb->getClockingEvent(), nullptr);
  const hldb::Operation *const edge = getOperation(cb->getClockingEvent()->getCondition(), vpiPosedgeOp);
  ASSERT_NE(edge, nullptr) << "posedge clk";
  EXPECT_EQ(getRootActual(getOperand(edge, 0)), getNet(itf, "clk"));
  const std::pair<const char *, int> ios[] = {
      {"a", vpiOutput}, {"b", vpiOutput}, {"doAdd", vpiOutput}, {"result", vpiInput}};
  ASSERT_NE(cb->getClockingIODecls(), nullptr);
  ASSERT_EQ(cb->getClockingIODecls()->size(), 4u);
  for (size_t i = 0; i < 4; ++i) {
    EXPECT_EQ(cb->getClockingIODecls()->at(i)->getName(), std::string_view(ios[i].first)) << i;
    EXPECT_EQ(cb->getClockingIODecls()->at(i)->getDirection(), ios[i].second) << ios[i].first;
  }
}

// bind ADD_SUB add_sub_if add_sub_if0( ... );
TEST_F(InterfaceBindingTest, BindDirective) {
  size_t count = 0;
  const hldb::BindDirective *bind = nullptr;
  for (const hldb::Unit *const u : *m_design->getUnits()) {
    if (u->getBindDirectives() == nullptr) continue;
    count += u->getBindDirectives()->size();
    if (!u->getBindDirectives()->empty()) bind = u->getBindDirectives()->at(0);
  }
  ASSERT_EQ(count, 1u) << "one bind directive";
  ASSERT_NE(bind, nullptr);
  const hldb::RefObj *const target = any_cast<hldb::RefObj>(bind->getBindTargetScope());
  ASSERT_NE(target, nullptr) << "target scope";
  EXPECT_EQ(target->getName(), std::string_view("ADD_SUB"));
  const hldb::RefInstance *const src = any_cast<hldb::RefInstance>(bind->getBindSourceInstance());
  ASSERT_NE(src, nullptr) << "bound instance";
  EXPECT_EQ(src->getName(), std::string_view("add_sub_if0"));
  EXPECT_EQ(getInstDefName(src), std::string_view("add_sub_if"));
}

// .clk(clk), .a(a0), .b(b0), .doAdd(doAdd0), .result(result0) are resolved in ADD_SUB (23.11).
TEST_F(InterfaceBindingTest, BindConnectionsResolveInTargetScope) {
  const hldb::Module *const m = getModule("ADD_SUB");
  ASSERT_NE(m, nullptr);
  const hldb::RefInstance *src = nullptr;
  for (const hldb::Unit *const u : *m_design->getUnits()) {
    if ((u->getBindDirectives() != nullptr) && !u->getBindDirectives()->empty()) {
      src = any_cast<hldb::RefInstance>(u->getBindDirectives()->at(0)->getBindSourceInstance());
    }
  }
  ASSERT_NE(src, nullptr) << "bound instance";
  ASSERT_NE(src->getArguments(), nullptr);
  const std::pair<const char *, const hldb::Any *> conns[] = {{"clk", getNet(m, "clk")},
                                                              {"a", getNet(m, "a0")},
                                                              {"b", getNet(m, "b0")},
                                                              {"doAdd", getNet(m, "doAdd0")},
                                                              {"result", getVar(m, "result0")}};
  ASSERT_EQ(src->getArguments()->size(), 5u);
  for (size_t i = 0; i < 5; ++i) {
    const hldb::NamedArgument *const a = src->getArguments()->at(i);
    EXPECT_EQ(a->getLowConn()->getName(), std::string_view(conns[i].first)) << i;
    ASSERT_NE(conns[i].second, nullptr) << conns[i].first;
    EXPECT_EQ(getRootActual(a->getHighConn()), conns[i].second) << "." << conns[i].first << " -> ADD_SUB";
  }
}

// bind TGT chk chk0(.x(d), .w(UNIT_W)); written in binder (line 54). The connections are seen from TGT
// (23.11): d is TGT's port, and UNIT_W is the compilation-unit parameter (line 44) that TGT sees
// (3.12.1). binder's own localparam UNIT_W (line 53) is visible only where the directive is written, so
// it must not be used.
TEST_F(InterfaceBindingTest, BindConnectionsSeeTargetCompilationUnit) {
  const hldb::Module *const tgt = getModule("TGT");
  ASSERT_NE(tgt, nullptr) << "TGT";
  const hldb::Module *const binder = getModule("binder");
  ASSERT_NE(binder, nullptr) << "binder";

  ASSERT_NE(binder->getBindDirectives(), nullptr) << "bind directive in binder";
  ASSERT_EQ(binder->getBindDirectives()->size(), 1u);
  const hldb::BindDirective *const bind = binder->getBindDirectives()->at(0);
  const hldb::RefObj *const target = any_cast<hldb::RefObj>(bind->getBindTargetScope());
  ASSERT_NE(target, nullptr) << "target scope";
  EXPECT_EQ(target->getName(), std::string_view("TGT"));
  const hldb::RefInstance *const src = any_cast<hldb::RefInstance>(bind->getBindSourceInstance());
  ASSERT_NE(src, nullptr) << "bound instance";
  EXPECT_EQ(src->getName(), std::string_view("chk0"));
  EXPECT_EQ(getInstDefName(src), std::string_view("chk"));

  const hldb::Parameter *unitW = nullptr;
  for (const hldb::Unit *const u : *m_design->getUnits()) {
    if (const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>("UNIT_W", u->getParameters())) unitW = p;
  }
  ASSERT_NE(unitW, nullptr) << "compilation-unit parameter UNIT_W";
  const hldb::Parameter *const localW = getParam(binder, "UNIT_W");
  ASSERT_NE(localW, nullptr) << "binder's localparam UNIT_W";
  ASSERT_NE(unitW, localW);

  // Port connections, in the order written.
  ASSERT_NE(src->getArguments(), nullptr);
  ASSERT_EQ(src->getArguments()->size(), 2u);
  const hldb::NamedArgument *const x = src->getArguments()->at(0);
  EXPECT_EQ(x->getLowConn()->getName(), std::string_view("x"));
  ASSERT_NE(getNet(tgt, "d"), nullptr) << "TGT's port d is a net";
  EXPECT_EQ(getRootActual(x->getHighConn()), getNet(tgt, "d")) << ".x(d) -> TGT's d";
  const hldb::NamedArgument *const w = src->getArguments()->at(1);
  EXPECT_EQ(w->getLowConn()->getName(), std::string_view("w"));
  EXPECT_EQ(getRootActual(w->getHighConn()), unitW) << ".w(UNIT_W) -> compilation-unit UNIT_W";
  EXPECT_NE(getRootActual(w->getHighConn()), localW) << "not binder's localparam";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
