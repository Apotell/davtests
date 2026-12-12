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

// Tests for tests/ImportPackage/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (packages and module definitions as written, RefInstance for instances).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - Modules GOOD and top and package lc_ctrl_pkg are declared
//   - lc_ctrl_pkg: local parameter TxWidth = 4 (6.20.1) and typedef unused_type_t = logic [TxWidth-1:0]
//   - top imports only lc_ctrl_pkg::unused_type_t (26.3 explicit import)
//   - top declares its own 'parameter int TxWidth = 1' (not local, int)
//   - 'assign o = TxWidth': o is the int variable of top, TxWidth is bound to top's own parameter, not to
//     the package one (26.3: an explicit import makes only the named item visible, and a local
//     declaration is found first)
//   - 'if (TxWidth == 1) begin GOOD good(); end': the condition is TxWidth == 1 with TxWidth bound to
//     top's parameter; the block holds the instance good of GOOD
//   - No errors: the whole file is legal
// Not checked:
//   - That the if block is selected for TxWidth = 1 (needs elaboration)
//
// Source under test (line numbers match the .sv file):
//    1  module GOOD();
//    2  endmodule
//    3
//    4  package lc_ctrl_pkg;
//    5     parameter int TxWidth = 4;
//    6     typedef logic [TxWidth-1:0] unused_type_t;
//    7  endpackage : lc_ctrl_pkg
//    8
//    9  module top;
//   10     import lc_ctrl_pkg::unused_type_t;
//   11     parameter int TxWidth = 1;
//   12     int           o;
//   13     assign o = TxWidth;
//   14
//   15    if (TxWidth == 1) begin
//   16       GOOD good();
//   17    end
//   18
//   19  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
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

class ImportPackageTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ImportPackage.hlc"}); }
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

TEST_F(ImportPackageTest, Declarations) {
  EXPECT_NE(getModule("GOOD"), nullptr);
  EXPECT_NE(getModule("top"), nullptr);
  const hldb::Package *const pkg = getPackage("lc_ctrl_pkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Parameter *const w = getParam(pkg, "TxWidth");
  ASSERT_NE(w, nullptr);
  EXPECT_TRUE(w->getLocalParam());
  expectConstant(w->getExpr(), "4", "package TxWidth");
  const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(getAliased(getTypedef(pkg, "unused_type_t")));
  ASSERT_NE(lt, nullptr) << "unused_type_t is logic [TxWidth-1:0]";
  ASSERT_NE(lt->getRanges(), nullptr);
  ASSERT_EQ(lt->getRanges()->size(), 1u);
  const hldb::Operation *const left = getOperation(lt->getRanges()->at(0)->getLeftExpr(), vpiSubOp);
  ASSERT_NE(left, nullptr);
  EXPECT_EQ(getRootActual(getOperand(left, 0)), w) << "TxWidth -> package parameter";
}

// import lc_ctrl_pkg::unused_type_t;
TEST_F(ImportPackageTest, ExplicitImport) {
  const hldb::PackageImport *const imp = getImport(getModule("top"), "lc_ctrl_pkg");
  ASSERT_NE(imp, nullptr);
  ASSERT_FALSE(imp->getItem().empty());
  EXPECT_EQ(imp->getItem(), std::string_view("unused_type_t"));
}

TEST_F(ImportPackageTest, LocalParameter) {
  const hldb::Parameter *const p = getParam(getModule("top"), "TxWidth");
  ASSERT_NE(p, nullptr) << "top's own TxWidth";
  EXPECT_FALSE(p->getLocalParam());
  expectInt(getTypeOf(p->getTypespec()), true, "TxWidth");
  expectConstant(p->getExpr(), "1", "TxWidth");
}

// assign o = TxWidth;
TEST_F(ImportPackageTest, AssignUsesLocalParameter) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const o = getVar(top, "o");
  ASSERT_NE(o, nullptr) << "int o";
  expectInt(getTypeOf(o->getTypespec()), true, "o");
  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = top->getContAssigns()->at(0);
  EXPECT_EQ(getRootActual(ca->getLhs()), o);
  EXPECT_EQ(getRootActual(ca->getRhs()), getParam(top, "TxWidth")) << "TxWidth -> top's parameter";
}

// if (TxWidth == 1) begin GOOD good(); end
TEST_F(ImportPackageTest, GenerateIf) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const std::vector<const hldb::GenIf *> gens = findGenerates<hldb::GenIf>(top->getGenStmts());
  ASSERT_EQ(gens.size(), 1u) << "one if generate construct";
  const hldb::Operation *const cond = getOperation(gens[0]->getCondition(), vpiEqOp);
  ASSERT_NE(cond, nullptr) << "TxWidth == 1";
  EXPECT_EQ(getRootActual(getOperand(cond, 0)), getParam(top, "TxWidth")) << "TxWidth -> top's parameter";
  expectConstant(getOperand(cond, 1), "1", "condition");
  std::vector<const hldb::RefInstance *> insts;
  collectInstances(gens[0]->getStmt(), &insts);
  ASSERT_EQ(insts.size(), 1u);
  EXPECT_EQ(insts[0]->getName(), std::string_view("good"));
  EXPECT_EQ(getInstDefName(insts[0]), std::string_view("GOOD"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(ImportPackageTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
