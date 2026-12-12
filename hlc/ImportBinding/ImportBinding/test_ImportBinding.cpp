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

// Tests for tests/ImportBinding/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (packages and module definitions as written, RefInstance for instances).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - Package lc_ctrl_pkg: 'parameter int TxWidth = 4' is a local parameter (6.20.1: in a package the
//     keyword parameter is a synonym for localparam), of type int (signed)
//   - typedef lc_tx_e is an enum whose base type is logic [TxWidth-1:0]; TxWidth is bound to the
//     package parameter; names in order On, Off with the values 4'b1010 and 4'b0101 (6.19)
//   - typedef lc_tx_t names lc_tx_e (6.18)
//   - 'parameter lc_tx_t LC_TX_DEFAULT = Off': local, of type lc_tx_t, value bound to the enum name Off of
//     lc_tx_e (6.19: the names of an enum are declared in the enclosing scope, here the package)
//   - Module top holds the wildcard import 'import lc_ctrl_pkg::*' (26.3)
//   - No errors: the whole file is legal
// Not checked:
//   - The ports of 'module top()' (the empty list is read either as no ports or as one empty port)
//   - Which package names top uses (it uses none)
//
// Source under test (line numbers match the .sv file):
//    1  package lc_ctrl_pkg;
//    2
//    3     parameter int TxWidth = 4;
//    4     typedef enum logic [TxWidth-1:0] {
//    5        On  = 4'b1010,
//    6       Off = 4'b0101
//    7      } lc_tx_e;
//    8
//    9      typedef lc_tx_e lc_tx_t;
//   10
//   11      parameter lc_tx_t LC_TX_DEFAULT = Off;
//   12
//   13  endpackage
//   14
//   15  module top();
//   16  import lc_ctrl_pkg::*;
//   17
//   18
//   19  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/int_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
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

#include <string_view>
#include <vector>

namespace hlc {

class ImportBindingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ImportBinding.hlc"}); }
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
};

TEST_F(ImportBindingTest, PackageParameter) {
  const hldb::Package *const pkg = getPackage("lc_ctrl_pkg");
  ASSERT_NE(pkg, nullptr) << "package lc_ctrl_pkg";
  const hldb::Parameter *const p = getParam(pkg, "TxWidth");
  ASSERT_NE(p, nullptr) << "TxWidth";
  EXPECT_TRUE(p->getLocalParam()) << "parameter in a package is a localparam (6.20.1)";
  expectInt(getTypeOf(p->getTypespec()), true, "TxWidth");
  expectConstant(p->getExpr(), "4", "TxWidth");
}

// typedef enum logic [TxWidth-1:0] { On = 4'b1010, Off = 4'b0101 } lc_tx_e;
TEST_F(ImportBindingTest, EnumTypedef) {
  const hldb::Package *const pkg = getPackage("lc_ctrl_pkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Enum *const en = getEnum(getTypedef(pkg, "lc_tx_e"));
  ASSERT_NE(en, nullptr) << "lc_tx_e is an enum typedef";
  const hldb::LogicTypespec *const base = any_cast<hldb::LogicTypespec>(getTypeOf(en->getBaseTypespec()));
  ASSERT_NE(base, nullptr) << "base type logic";
  ASSERT_NE(base->getRanges(), nullptr);
  ASSERT_EQ(base->getRanges()->size(), 1u);
  const hldb::Range *const r = base->getRanges()->at(0);
  const hldb::Operation *const left = getOperation(r->getLeftExpr(), vpiSubOp);
  ASSERT_NE(left, nullptr) << "left bound TxWidth-1";
  EXPECT_EQ(getRootActual(getOperand(left, 0)), getParam(pkg, "TxWidth")) << "TxWidth -> package parameter";
  expectConstant(getOperand(left, 1), "1", "left bound");
  expectConstant(r->getRightExpr(), "0", "right bound");
  ASSERT_NE(en->getEnumConsts(), nullptr);
  ASSERT_EQ(en->getEnumConsts()->size(), 2u);
  const std::pair<const char *, const char *> consts[] = {{"On", "4'b1010"}, {"Off", "4'b0101"}};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::EnumConst *const c = en->getEnumConsts()->at(i);
    EXPECT_EQ(c->getName(), std::string_view(consts[i].first)) << i;
    expectConstant(c->getValue(), consts[i].second, consts[i].first);
  }
}

// typedef lc_tx_e lc_tx_t;
TEST_F(ImportBindingTest, TypedefOfTypedef) {
  const hldb::Typespec *const alias = getAliased(getTypedef(getPackage("lc_ctrl_pkg"), "lc_tx_t"));
  ASSERT_NE(alias, nullptr) << "typedef lc_tx_t";
  EXPECT_EQ(alias->getName(), std::string_view("lc_tx_e"));
  const hldb::TypedefTypespec *const ref = any_cast<hldb::TypedefTypespec>(alias);
  ASSERT_NE(ref, nullptr) << "a reference to the typedef lc_tx_e";
  EXPECT_EQ(ref->getTypedef(), getTypedef(getPackage("lc_ctrl_pkg"), "lc_tx_e"));
  EXPECT_NE(any_cast<hldb::EnumTypespec>(hldb::getTypedefTarget(alias)), nullptr) << "lc_tx_t is the enum";
}

// parameter lc_tx_t LC_TX_DEFAULT = Off;
TEST_F(ImportBindingTest, EnumTypedParameter) {
  const hldb::Package *const pkg = getPackage("lc_ctrl_pkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Parameter *const p = getParam(pkg, "LC_TX_DEFAULT");
  ASSERT_NE(p, nullptr) << "LC_TX_DEFAULT";
  EXPECT_TRUE(p->getLocalParam());
  const hldb::Typespec *const ts = getTypeOf(p->getTypespec());
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getName(), std::string_view("lc_tx_t"));
  const hldb::TypedefTypespec *const ref = any_cast<hldb::TypedefTypespec>(ts);
  ASSERT_NE(ref, nullptr) << "a reference to the typedef lc_tx_t";
  EXPECT_EQ(ref->getTypedef(), getTypedef(pkg, "lc_tx_t"));
  const hldb::EnumConst *const off = getEnumConst(getEnum(getTypedef(pkg, "lc_tx_e")), "Off");
  ASSERT_NE(off, nullptr);
  EXPECT_EQ(getRootActual(p->getExpr()), off) << "Off -> enum name Off of lc_tx_e";
}

// import lc_ctrl_pkg::*;
TEST_F(ImportBindingTest, WildcardImport) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::PackageImport *const imp = getImport(top, "lc_ctrl_pkg");
  ASSERT_NE(imp, nullptr) << "import lc_ctrl_pkg::*";
  ASSERT_FALSE(imp->getItem().empty());
  EXPECT_EQ(imp->getItem(), std::string_view("*"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(ImportBindingTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
