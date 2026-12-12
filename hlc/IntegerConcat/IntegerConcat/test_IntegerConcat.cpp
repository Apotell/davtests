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

// Tests for tests/IntegerConcat/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - pkg: every 'parameter' is local (6.20.1); FLASH_INFO_PER_BANK = 4, InfosPerBank ->
//     FLASH_INFO_PER_BANK, InfoPageW = $clog2(InfosPerBank) (20.8.1), NumSeeds 2, CreatorInfoPage 1,
//     OwnerInfoPage 2, all int
//   - SeedInfoPageSel: logic with two packed dimensions [NumSeeds-1:0][InfoPageW-1:0] (7.4.1), value
//     the concatenation {CreatorInfoPage, OwnerInfoPage} (11.4.12) of two int parameters
//   - test: 'parameter logic [3:0] p' with no default is legal in a parameter port list (6.20.1)
//   - dut: wildcard import of pkg; instance t of test with the override .p(SeedInfoPageSel) bound to
//     the package parameter
//   - No errors (the value is truncated to the 4-bit p, which is legal)
// Not checked:
//   - The evaluated value of SeedInfoPageSel (64 bits truncated to 4): elaboration
//
// Source under test (line numbers match the .sv file):
//    1  package pkg;
//    2  localparam int FLASH_INFO_PER_BANK=4;
//    3  parameter int InfosPerBank    = FLASH_INFO_PER_BANK;
//    4  parameter int InfoPageW       = $clog2(InfosPerBank);
//    5  parameter int NumSeeds = 2;
//    6  parameter int CreatorInfoPage = 1;
//    7  parameter int OwnerInfoPage = 2;
//    8  parameter logic [NumSeeds-1:0][InfoPageW-1:0] SeedInfoPageSel =
//    9  {
//   10    CreatorInfoPage,
//   11    OwnerInfoPage
//   12  };
//   13
//   14  endpackage
//   15
//   16  module test #(
//   17    parameter logic [3:0] p
//   18  )
//   19  ();
//   20  endmodule
//   21
//   22  module dut();
//   23  import pkg::*;
//   24
//   25  test #(.p(SeedInfoPageSel)) t();
//   26  endmodule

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
#include <hldb/sys_func_call.h>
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

class IntegerConcatTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IntegerConcat.hlc"}); }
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

// localparam int FLASH_INFO_PER_BANK=4; parameter int InfosPerBank = ...; InfoPageW = $clog2(...); ...
TEST_F(IntegerConcatTest, PackageParameters) {
  const hldb::Package *const pkg = getPackage("pkg");
  ASSERT_NE(pkg, nullptr) << "pkg";
  const char *const names[] = {"FLASH_INFO_PER_BANK", "InfosPerBank", "InfoPageW", "NumSeeds",
                               "CreatorInfoPage",     "OwnerInfoPage"};
  for (const char *const n : names) {
    const hldb::Parameter *const p = getParam(pkg, n);
    ASSERT_NE(p, nullptr) << n;
    EXPECT_TRUE(p->getLocalParam()) << n << ": package parameters are local";
    expectInt(getTypeOf(p->getTypespec()), true, n);
  }
  expectConstant(getParam(pkg, "FLASH_INFO_PER_BANK")->getExpr(), "4", "FLASH_INFO_PER_BANK");
  EXPECT_EQ(getRootActual(getParam(pkg, "InfosPerBank")->getExpr()), getParam(pkg, "FLASH_INFO_PER_BANK"));
  const hldb::SysFuncCall *const clog2 = any_cast<hldb::SysFuncCall>(getParam(pkg, "InfoPageW")->getExpr());
  ASSERT_NE(clog2, nullptr) << "$clog2(...)";
  EXPECT_EQ(clog2->getName(), std::string_view("$clog2"));
  EXPECT_EQ(getRootActual(getCallArg(clog2, 0)), getParam(pkg, "InfosPerBank"));
  expectConstant(getParam(pkg, "NumSeeds")->getExpr(), "2", "NumSeeds");
  expectConstant(getParam(pkg, "CreatorInfoPage")->getExpr(), "1", "CreatorInfoPage");
  expectConstant(getParam(pkg, "OwnerInfoPage")->getExpr(), "2", "OwnerInfoPage");
}

// parameter logic [NumSeeds-1:0][InfoPageW-1:0] SeedInfoPageSel = { CreatorInfoPage, OwnerInfoPage };
TEST_F(IntegerConcatTest, TwoDimensionalPackedConcat) {
  const hldb::Package *const pkg = getPackage("pkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Parameter *const p = getParam(pkg, "SeedInfoPageSel");
  ASSERT_NE(p, nullptr) << "SeedInfoPageSel";
  const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(getTypeOf(p->getTypespec()));
  ASSERT_NE(lt, nullptr) << "logic";
  ASSERT_NE(lt->getRanges(), nullptr);
  ASSERT_EQ(lt->getRanges()->size(), 2u) << "two packed dimensions";
  const char *const dims[] = {"NumSeeds", "InfoPageW"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::Operation *const left = getOperation(lt->getRanges()->at(i)->getLeftExpr(), vpiSubOp);
    ASSERT_NE(left, nullptr) << dims[i] << "-1";
    EXPECT_EQ(getRootActual(getOperand(left, 0)), getParam(pkg, dims[i])) << dims[i];
    expectConstant(getOperand(left, 1), "1", dims[i]);
    expectConstant(lt->getRanges()->at(i)->getRightExpr(), "0", dims[i]);
  }
  const hldb::Operation *const cat = getOperation(p->getExpr(), vpiConcatOp);
  ASSERT_NE(cat, nullptr) << "concatenation";
  ASSERT_EQ(cat->getOperands()->size(), 2u);
  EXPECT_EQ(getRootActual(getOperand(cat, 0)), getParam(pkg, "CreatorInfoPage"));
  EXPECT_EQ(getRootActual(getOperand(cat, 1)), getParam(pkg, "OwnerInfoPage"));
}

// module test #( parameter logic [3:0] p ) ();
TEST_F(IntegerConcatTest, ParameterWithoutDefault) {
  const hldb::Module *const test = getModule("test");
  ASSERT_NE(test, nullptr) << "test";
  const hldb::Parameter *const p = getParam(test, "p");
  ASSERT_NE(p, nullptr) << "p";
  EXPECT_FALSE(p->getLocalParam());
  expectLogic(getTypeOf(p->getTypespec()), "3", "0", "p");
  EXPECT_EQ(p->getExpr(), nullptr) << "no default value";
}

// import pkg::*; test #(.p(SeedInfoPageSel)) t();
TEST_F(IntegerConcatTest, OverrideFromImportedParameter) {
  const hldb::Module *const dut = getModule("dut");
  ASSERT_NE(dut, nullptr) << "dut";
  ASSERT_NE(getImport(dut, "pkg"), nullptr) << "import pkg::*";
  const hldb::RefInstance *const t = getRefInst(dut, "t");
  ASSERT_NE(t, nullptr) << "instance t";
  EXPECT_EQ(getInstDefName(t), std::string_view("test"));
  const hldb::ParamAssign *const pa = getParamAssign(t, "p");
  ASSERT_NE(pa, nullptr) << ".p(...)";
  EXPECT_TRUE(pa->getConnByName());
  EXPECT_EQ(getRootActual(pa->getRhs()), getParam(getPackage("pkg"), "SeedInfoPageSel")) << "-> pkg parameter";
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IntegerConcatTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
