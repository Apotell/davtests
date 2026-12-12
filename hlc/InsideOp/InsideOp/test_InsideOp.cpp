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

// Tests for tests/InsideOp/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - get_e: enum with base type int (6.19) and the explicit values Get0..Get4 = 0..4, GetDefault = 100
//   - Module top imports my_pkg in its header (26.4), before the parameter port list
//   - GetWhat: of type get_e, default Get3 -> enum name
//   - The if-else-if generate chain (27.5) in order:
//     GetWhat inside {Get0, GetDefault} (11.4.13) -> gen_zero: assign out = 0
//     GetWhat == Get1 -> gen_one: assign out = 1
//     GetWhat inside {Get2, Get3} -> gen_two: assign out = 2 and instance good of GOOD
//     GetWhat == Get4 -> gen_three: assign out = 3
//     else -> gen_invalid: assign out = 255
//   - Every 'out' -> the output int port variable of top; every enum name -> my_pkg's get_e
//   - No errors
// Not checked:
//   - Which branch is taken (GetWhat = Get3 selects gen_two): elaboration
//
// Source under test (line numbers match the .sv file):
//    1  package my_pkg;
//    2
//    3    typedef enum int {
//    4      Get0 = 0,
//    5      Get1 = 1,
//    6      Get2 = 2,
//    7      Get3 = 3,
//    8      Get4 = 4,
//    9      GetDefault = 100
//   10    } get_e;
//   11
//   12  endpackage
//   13
//   14  module GOOD();
//   15  endmodule
//   16
//   17  module top
//   18  import my_pkg::*;
//   19  #(
//   20      parameter get_e GetWhat = Get3
//   21  ) (
//   22      output int out
//   23  );
//   24
//   25    if (GetWhat inside {Get0, GetDefault}) begin : gen_zero
//   26      assign out = 0;
//   27    end else if (GetWhat == Get1) begin : gen_one
//   28      assign out = 1;
//   29    end else if (GetWhat inside {Get2, Get3}) begin : gen_two
//   30      assign out = 2;
//   31      GOOD good();
//   32    end else if (GetWhat == Get4) begin : gen_three
//   33      assign out = 3;
//   34    end else begin : gen_invalid
//   35      assign out = 255;
//   36    end
//   37
//   38  endmodule // top

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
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
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class InsideOpTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "InsideOp.hlc"}); }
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

// typedef enum int { Get0 = 0, ..., GetDefault = 100 } get_e;
TEST_F(InsideOpTest, IntEnum) {
  const hldb::Enum *const en = getEnum(getTypedef(getPackage("my_pkg"), "get_e"));
  ASSERT_NE(en, nullptr) << "get_e";
  expectInt(getTypeOf(en->getBaseTypespec()), true, "base type int");
  const std::pair<const char *, const char *> consts[] = {{"Get0", "0"}, {"Get1", "1"}, {"Get2", "2"},
                                                          {"Get3", "3"}, {"Get4", "4"}, {"GetDefault", "100"}};
  ASSERT_NE(en->getEnumConsts(), nullptr);
  ASSERT_EQ(en->getEnumConsts()->size(), 6u);
  for (size_t i = 0; i < 6; ++i) {
    EXPECT_EQ(en->getEnumConsts()->at(i)->getName(), std::string_view(consts[i].first)) << i;
    expectConstant(en->getEnumConsts()->at(i)->getValue(), consts[i].second, consts[i].first);
  }
}

// module top import my_pkg::*; #( parameter get_e GetWhat = Get3 ) ( output int out );
TEST_F(InsideOpTest, HeaderImportAndEnumParameter) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "top";
  ASSERT_NE(getImport(top, "my_pkg"), nullptr) << "header import";
  const hldb::Parameter *const p = getParam(top, "GetWhat");
  ASSERT_NE(p, nullptr) << "GetWhat";
  EXPECT_FALSE(p->getLocalParam());
  const hldb::TypedefTypespec *const ts = any_cast<hldb::TypedefTypespec>(getTypeOf(p->getTypespec()));
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getTypedef(), getTypedef(getPackage("my_pkg"), "get_e")) << "type get_e from my_pkg";
  EXPECT_EQ(getRootActual(p->getExpr()), getEnumConst(getEnum(getTypedef(getPackage("my_pkg"), "get_e")), "Get3"));
  const hldb::Port *const out = getPort(top, "out");
  ASSERT_NE(out, nullptr);
  EXPECT_EQ(out->getDirection(), vpiOutput);
}

// if (... inside ...) ... else if (== Get1) ... else if (inside) ... else if (== Get4) ... else ...
TEST_F(InsideOpTest, IfElseChainWithInside) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Enum *const en = getEnum(getTypedef(getPackage("my_pkg"), "get_e"));
  const hldb::Parameter *const what = getParam(top, "GetWhat");
  const hldb::Variable *const out = getVar(top, "out");
  ASSERT_NE(out, nullptr) << "out is a variable (output int)";
  struct Branch {
    int m_op;
    std::vector<const char *> m_values;
    const char *m_block;
    const char *m_out;
  };
  const Branch branches[] = {{vpiInsideOp, {"Get0", "GetDefault"}, "gen_zero", "0"},
                             {vpiEqOp, {"Get1"}, "gen_one", "1"},
                             {vpiInsideOp, {"Get2", "Get3"}, "gen_two", "2"},
                             {vpiEqOp, {"Get4"}, "gen_three", "3"}};
  const std::vector<const hldb::GenIfElse *> top_if = findGenerates<hldb::GenIfElse>(top->getGenStmts());
  ASSERT_EQ(top_if.size(), 1u) << "one if-else generate chain";
  const hldb::GenIfElse *g = top_if[0];
  for (const Branch &b : branches) {
    ASSERT_NE(g, nullptr) << b.m_block;
    const hldb::Operation *const cond = getOperation(g->getCondition(), b.m_op);
    ASSERT_NE(cond, nullptr) << b.m_block << " condition operator";
    EXPECT_EQ(getRootActual(getOperand(cond, 0)), what) << b.m_block << ": GetWhat -> parameter";
    if (b.m_op == vpiInsideOp) {
      const hldb::Operation *const set = getOperation(getOperand(cond, 1), vpiConcatOp);
      ASSERT_NE(set, nullptr) << b.m_block << ": open range list";
      ASSERT_EQ(set->getOperands()->size(), b.m_values.size()) << b.m_block;
      for (size_t i = 0; i < b.m_values.size(); ++i) {
        EXPECT_EQ(getRootActual(getOperand(set, i)), getEnumConst(en, b.m_values[i])) << b.m_block << " " << i;
      }
    } else {
      EXPECT_EQ(getRootActual(getOperand(cond, 1)), getEnumConst(en, b.m_values[0])) << b.m_block;
    }
    EXPECT_EQ(g->getStmt()->getName(), std::string_view(b.m_block));
    const std::vector<const hldb::ContAssign *> assigns = getBlockAssigns(g->getStmt());
    ASSERT_EQ(assigns.size(), 1u) << b.m_block;
    EXPECT_EQ(getRootActual(assigns[0]->getLhs()), out) << b.m_block;
    expectConstant(assigns[0]->getRhs(), b.m_out, b.m_block);
    const hldb::Any *const next = g->getElseStmt();
    if (std::string_view(b.m_block) == "gen_three") {
      ASSERT_NE(next, nullptr) << "final else";
      EXPECT_EQ(next->getName(), std::string_view("gen_invalid"));
      const std::vector<const hldb::ContAssign *> last = getBlockAssigns(next);
      ASSERT_EQ(last.size(), 1u);
      EXPECT_EQ(getRootActual(last[0]->getLhs()), out);
      expectConstant(last[0]->getRhs(), "255", "gen_invalid");
      g = nullptr;
    } else {
      g = any_cast<hldb::GenIfElse>(next);
    }
  }
}

// GOOD good(); inside gen_two
TEST_F(InsideOpTest, InstanceInsideBranch) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const std::vector<const hldb::GenIfElse *> chain = findGenerates<hldb::GenIfElse>(top->getGenStmts());
  ASSERT_EQ(chain.size(), 1u);
  const hldb::GenIfElse *const one = any_cast<hldb::GenIfElse>(chain[0]->getElseStmt());
  ASSERT_NE(one, nullptr);
  const hldb::GenIfElse *const two = any_cast<hldb::GenIfElse>(one->getElseStmt());
  ASSERT_NE(two, nullptr);
  std::vector<const hldb::RefInstance *> insts;
  collectInstances(two->getStmt(), &insts);
  ASSERT_EQ(insts.size(), 1u) << "gen_two holds one instance";
  EXPECT_EQ(insts[0]->getName(), std::string_view("good"));
  EXPECT_EQ(getInstDefName(insts[0]), std::string_view("GOOD"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(InsideOpTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
