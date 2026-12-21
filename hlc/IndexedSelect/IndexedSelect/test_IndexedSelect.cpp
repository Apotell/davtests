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

// Tests for tests/IndexedSelect/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - 'parameter FOO=3': a parameter with value 3 (not local: it is in a module body without a
//     parameter port list, 6.20.1)
//   - 'parameter FOO_REPL={FOO{32'd4}}': a replication (11.4.12.1) with the count FOO (bound to the
//     parameter) of the concatenation {32'd4}
//   - 'parameter DEBUG = FOO_REPL[0+:32]': an ascending indexed part-select with base 0 and width 32
//   - The generate region holds one loop generate (27.4) with the condition i < FOO_REPL[0+:32]
//     (i bound to the genvar) and the named block genfoo
//   - '$display("test");' directly inside a generate block is an error: only the elaboration system
//     tasks $fatal, $error, $warning and $info may be module or generate items (A.1.4, 20.10.1)
//   - items: any other system task written as a module item, in a generate region, or as the body of a
//     generate if without begin-end, is an error at that call (A.1.4, A.4.2); '$info' as a module item
//     and '$display' inside an initial procedure are legal
//   - items_if, items_prog: the same holds for an interface item and a program item (A.1.6, A.1.7)
// Not checked:
//   - The loop bound after evaluation (FOO_REPL[0+:32] is 4): elaboration
//   - The number of genfoo blocks created: elaboration
//
// Source under test (line numbers match the .sv file):
//    1  module test;
//    2
//    3  parameter FOO=3;
//    4  parameter FOO_REPL={FOO{32'd4}};
//    5
//    6  parameter DEBUG = FOO_REPL[0+:32];
//    7
//    8
//    9  generate
//   10      genvar i;
//   11      for (i = 0; i < FOO_REPL[0+:32]; i=i+1) begin : genfoo
//   12          $display("test");
//   13      end
//   14  endgenerate
//   15
//   16
//   17  endmodule
//   18
//   19  module items;
//   20    $display("item");
//   21    if (1) $display("bare");
//   22    $finish;
//   23    $info("legal");
//   24    initial $display("procedural");
//   25    generate $display("region"); endgenerate
//   26  endmodule
//   27
//   28  interface items_if;
//   29    $write("interface item");
//   30  endinterface
//   31
//   32  program items_prog;
//   33    $display("program item");
//   34  endprogram

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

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
#include <hldb/initial.h>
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
#include <hldb/sys_task_call.h>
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

class IndexedSelectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IndexedSelect.hlc"}); }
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
};

// parameter FOO=3;
TEST_F(IndexedSelectTest, Parameter) {
  const hldb::Module *const test = getModule("test");
  ASSERT_NE(test, nullptr) << "module test";
  const hldb::Parameter *const p = getParam(test, "FOO");
  ASSERT_NE(p, nullptr) << "FOO";
  EXPECT_FALSE(p->getLocalParam()) << "a module with no parameter port list: parameter stays overridable";
  expectConstant(p->getExpr(), "3", "FOO");
}

// parameter FOO_REPL={FOO{32'd4}};
TEST_F(IndexedSelectTest, Replication) {
  const hldb::Module *const test = getModule("test");
  ASSERT_NE(test, nullptr);
  const hldb::Parameter *const p = getParam(test, "FOO_REPL");
  ASSERT_NE(p, nullptr) << "FOO_REPL";
  const hldb::Operation *const repl = getOperation(p->getExpr(), vpiMultiConcatOp);
  ASSERT_NE(repl, nullptr) << "replication";
  EXPECT_EQ(getRootActual(getOperand(repl, 0)), getParam(test, "FOO")) << "count FOO -> the parameter";
  const hldb::Operation *const cat = getOperation(getOperand(repl, 1), vpiConcatOp);
  ASSERT_NE(cat, nullptr) << "replicated concatenation";
  ASSERT_EQ(cat->getOperands()->size(), 1u);
  expectConstant(getOperand(cat, 0), "32'd4", "replicated element");
}

// parameter DEBUG = FOO_REPL[0+:32];
TEST_F(IndexedSelectTest, IndexedPartSelectOfParameter) {
  const hldb::Module *const test = getModule("test");
  ASSERT_NE(test, nullptr);
  const hldb::Parameter *const p = getParam(test, "DEBUG");
  ASSERT_NE(p, nullptr) << "DEBUG";
  const hldb::IndexedRange *const r = getIndexedRangeOf(p->getExpr(), getParam(test, "FOO_REPL"), vpiPosIndexed);
  ASSERT_NE(r, nullptr) << "FOO_REPL[0+:32]";
  expectConstant(r->getBaseExpr(), "0", "base");
  expectConstant(r->getWidthExpr(), "32", "width");
}

// for (i = 0; i < FOO_REPL[0+:32]; i=i+1) begin : genfoo ... end
TEST_F(IndexedSelectTest, LoopGenerate) {
  const hldb::Module *const test = getModule("test");
  ASSERT_NE(test, nullptr);
  const std::vector<const hldb::GenFor *> loops = findGenerates<hldb::GenFor>(test->getGenStmts());
  ASSERT_EQ(loops.size(), 1u) << "one loop generate";
  const hldb::Operation *const cond = getOperation(loops[0]->getCondition(), vpiLtOp);
  ASSERT_NE(cond, nullptr) << "condition i < FOO_REPL[0+:32]";
  EXPECT_EQ(getRootActual(getOperand(cond, 0))->getName(), std::string_view("i")) << "genvar i";
  const hldb::IndexedRange *const r = getIndexedRangeOf(getOperand(cond, 1), getParam(test, "FOO_REPL"), vpiPosIndexed);
  ASSERT_NE(r, nullptr) << "bound FOO_REPL[0+:32]";
  expectConstant(r->getBaseExpr(), "0", "base");
  expectConstant(r->getWidthExpr(), "32", "width");
  const hldb::GenBlock *const block = any_cast<hldb::GenBlock>(loops[0]->getStmt());
  ASSERT_NE(block, nullptr) << "named block";
  EXPECT_EQ(block->getName(), std::string_view("genfoo"));
}

// $display("test"); as a generate item (line 12) is not allowed: A.1.4 permits only the elaboration
// severity tasks there.
TEST_F(IndexedSelectTest, DisplayAsGenerateItemIsError) {
  EXPECT_NE(findEvent(EventType::CompIllegalSystemTaskItem, "$display", 12, 9), nullptr)
      << "$display is not a module or generate item";
}

// Only $fatal, $error, $warning and $info may be module or generate items (A.1.4 module_common_item,
// A.4.2 generate_region and generate_block; 20.10.1).
TEST_F(IndexedSelectTest, NonElaborationSystemTaskAsItemIsError) {
  EXPECT_NE(findEvent(EventType::CompIllegalSystemTaskItem, "$display", 20, 3), nullptr) << "module item";
  EXPECT_NE(findEvent(EventType::CompIllegalSystemTaskItem, "$display", 21, 10), nullptr)
      << "body of a generate if without begin-end";
  EXPECT_NE(findEvent(EventType::CompIllegalSystemTaskItem, "$finish", 22, 3), nullptr) << "module item";
  EXPECT_NE(findEvent(EventType::CompIllegalSystemTaskItem, "$display", 25, 12), nullptr) << "generate region item";
}

// The same rule for interface items (A.1.6 interface_or_generate_item) and program items (A.1.7
// program_generate_item): only the elaboration severity tasks may be written there.
TEST_F(IndexedSelectTest, NonElaborationSystemTaskAsInterfaceOrProgramItemIsError) {
  EXPECT_NE(findEvent(EventType::CompIllegalSystemTaskItem, "$write", 29, 3), nullptr) << "interface item";
  EXPECT_NE(findEvent(EventType::CompIllegalSystemTaskItem, "$display", 33, 3), nullptr) << "program item";
}

// $info is an elaboration severity task, a legal module item (A.1.4); $display in an initial procedure
// is a statement (A.6.9).
TEST_F(IndexedSelectTest, ElaborationSeverityTaskAsItemIsKept) {
  const hldb::Module *const items = getModule("items");
  ASSERT_NE(items, nullptr);
  const hldb::SysTaskCall *const info = hldb::findByName<hldb::SysTaskCall>("$info", items->getSysTaskCalls());
  ASSERT_NE(info, nullptr) << "$info is a module item of items";
  EXPECT_EQ(info->getParent(), items);
  ASSERT_NE(items->getProcesses(), nullptr);
  ASSERT_EQ(items->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(items->getProcesses()->front());
  ASSERT_NE(initial, nullptr) << "the initial procedure";
  const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(initial->getStmt());
  ASSERT_NE(display, nullptr) << "$display is the initial procedure's statement";
  EXPECT_EQ(display->getName(), std::string_view("$display"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
