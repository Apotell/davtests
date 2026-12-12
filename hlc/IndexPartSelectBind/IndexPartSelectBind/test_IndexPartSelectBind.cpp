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

// Tests for tests/IndexPartSelectBind/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - typedef uvm_reg_bus_op is an unpacked struct (7.2) with one member 'data'
//   - 'uvm_reg_data_t' (line 5) and 'uvm_sequence_item' (line 10) are not declared anywhere: each use is
//     an error (6.18: a type name must be declared before use)
//   - 'nbytes' (line 12) and 'gp' (line 17) are not declared: each use is an error (23.9 name resolution)
//   - Class tt declares the method reg2bus: a function, virtual (8.20), automatic (8.6: class methods
//     are automatic)
//   - Argument rw has direction ref (13.5.2, 'const ref') and type uvm_reg_bus_op (the package typedef)
//   - Body: a for loop (12.7.1) with init 'int i = 0' (a loop variable), condition i < nbytes,
//     step i++ (post-increment, 11.4.2)
//   - Loop body 'rw.data[i] = rw.data[i*8+:8]': LHS selects bit i of member data, RHS is an indexed
//     part-select (+:, base i*8, width 8) of member data
//   - The function ends with a return statement
// Not checked:
//   - The const qualifier of 'const ref' (no model property is checked)
//   - The return type (it names an undeclared type)
//   - Widths of the select (data has an undefined type)
//
// Source under test (line numbers match the .sv file):
//    1  package pkg;
//    2
//    3
//    4  typedef struct {
//    5    uvm_reg_data_t data;
//    6  } uvm_reg_bus_op;
//    7
//    8  class tt;
//    9
//   10  virtual function uvm_sequence_item reg2bus(const ref uvm_reg_bus_op rw);
//   11
//   12  for (int i = 0; i < nbytes; i++) begin
//   13     rw.data[i] = rw.data[i*8+:8];
//   14
//   15  end
//   16
//   17  return gp;
//   18
//   19  endfunction
//   20
//   21  endclass
//   22
//   23  endpackage
//   24

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/for_stmt.h>
#include <hldb/function.h>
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
#include <hldb/io_decl.h>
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
#include <hldb/return_stmt.h>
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

class IndexPartSelectBindTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IndexPartSelectBind.hlc"}); }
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

// uvm_reg_data_t (line 5) and uvm_sequence_item (line 10) are not declared.
TEST_F(IndexPartSelectBindTest, UndefinedTypesAreErrors) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "uvm_reg_data_t", 5), nullptr)
      << "struct member type uvm_reg_data_t is undefined";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "uvm_sequence_item", 10), nullptr)
      << "return type uvm_sequence_item is undefined";
}

// nbytes (line 12) and gp (line 17) are not declared.
TEST_F(IndexPartSelectBindTest, UndefinedNamesAreErrors) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "nbytes", 12), nullptr) << "nbytes is undeclared";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "gp", 17), nullptr) << "gp is undeclared";
}

// typedef struct { uvm_reg_data_t data; } uvm_reg_bus_op;
TEST_F(IndexPartSelectBindTest, UnpackedStruct) {
  const hldb::Struct *const st = getStruct(getTypedef(getPackage("pkg"), "uvm_reg_bus_op"));
  ASSERT_NE(st, nullptr) << "uvm_reg_bus_op is a struct typedef";
  EXPECT_FALSE(st->getPacked()) << "declared without 'packed'";
  ASSERT_NE(st->getMembers(), nullptr);
  ASSERT_EQ(st->getMembers()->size(), 1u);
  EXPECT_EQ(st->getMembers()->at(0)->getName(), std::string_view("data"));
}

// virtual function uvm_sequence_item reg2bus(const ref uvm_reg_bus_op rw);
TEST_F(IndexPartSelectBindTest, VirtualMethodWithRefArgument) {
  const hldb::Package *const pkg = getPackage("pkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::ClassDefn *const tt = hldb::findByName<hldb::ClassDefn>("tt", pkg->getClassDefns());
  ASSERT_NE(tt, nullptr) << "class tt";
  const hldb::Function *const f = hldb::findByName<hldb::Function>("reg2bus", tt->getMethods());
  ASSERT_NE(f, nullptr) << "function reg2bus";
  EXPECT_TRUE(f->getVirtual()) << "declared virtual";
  EXPECT_TRUE(f->getAutomatic()) << "class methods are automatic";
  ASSERT_NE(f->getIODecls(), nullptr);
  ASSERT_EQ(f->getIODecls()->size(), 1u) << "one argument";
  const hldb::IODecl *const rw = f->getIODecls()->at(0);
  EXPECT_EQ(rw->getName(), std::string_view("rw"));
  EXPECT_EQ(rw->getDirection(), vpiRef) << "const ref";
  const hldb::TypedefTypespec *const ts = any_cast<hldb::TypedefTypespec>(getTypeOf(rw->getTypespec()));
  ASSERT_NE(ts, nullptr) << "rw has a typedef type";
  EXPECT_EQ(ts->getTypedef(), getTypedef(pkg, "uvm_reg_bus_op")) << "rw -> uvm_reg_bus_op";
}

// for (int i = 0; i < nbytes; i++) begin rw.data[i] = rw.data[i*8+:8]; end  return gp;
TEST_F(IndexPartSelectBindTest, LoopBody) {
  const hldb::Package *const pkg = getPackage("pkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::ClassDefn *const tt = hldb::findByName<hldb::ClassDefn>("tt", pkg->getClassDefns());
  ASSERT_NE(tt, nullptr);
  const hldb::Function *const f = hldb::findByName<hldb::Function>("reg2bus", tt->getMethods());
  ASSERT_NE(f, nullptr);
  const hldb::AnyCollection *const stmts = getBlockItems(f->getStmt());
  ASSERT_NE(stmts, nullptr) << "function body";
  ASSERT_EQ(stmts->size(), 2u) << "a for loop and a return";
  EXPECT_EQ(stmts->at(1)->getAnyType(), hldb::AnyType::ReturnStmt) << "return gp";
  const hldb::ForStmt *const loop = any_cast<hldb::ForStmt>(stmts->at(0));
  ASSERT_NE(loop, nullptr) << "for loop";

  // int i = 0
  ASSERT_NE(loop->getForInitStmts(), nullptr);
  ASSERT_EQ(loop->getForInitStmts()->size(), 1u);
  const hldb::Assignment *const init = any_cast<hldb::Assignment>(loop->getForInitStmts()->at(0));
  ASSERT_NE(init, nullptr) << "init assignment";
  const hldb::Variable *const i = any_cast<hldb::Variable>(getRootActual(init->getLhs()));
  ASSERT_NE(i, nullptr) << "i is the loop variable";
  EXPECT_EQ(i->getName(), std::string_view("i"));
  expectConstant(init->getRhs(), "0", "init");

  // i < nbytes
  const hldb::Operation *const cond = getOperation(loop->getCondition(), vpiLtOp);
  ASSERT_NE(cond, nullptr) << "condition i < nbytes";
  EXPECT_EQ(getRootActual(getOperand(cond, 0)), i);

  // i++
  ASSERT_NE(loop->getForIncStmts(), nullptr);
  ASSERT_EQ(loop->getForIncStmts()->size(), 1u);
  const hldb::Operation *const inc = getOperation(loop->getForIncStmts()->at(0), vpiPostIncOp);
  ASSERT_NE(inc, nullptr) << "step i++";
  EXPECT_EQ(getRootActual(getOperand(inc, 0)), i);

  // rw.data[i] = rw.data[i*8+:8];
  const hldb::AnyCollection *const body = getBlockItems(loop->getStmt());
  ASSERT_NE(body, nullptr) << "begin-end loop body";
  ASSERT_EQ(body->size(), 1u);
  const hldb::Assignment *const as = any_cast<hldb::Assignment>(body->at(0));
  ASSERT_NE(as, nullptr) << "blocking assignment";
  const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(as->getLhs());
  ASSERT_NE(lhs, nullptr) << "LHS rw.data[i]";
  const hldb::BitSelect *const bit = any_cast<hldb::BitSelect>(lhs->getActual());
  ASSERT_NE(bit, nullptr) << "rw.data[i] is a bit-select of the member data";
  EXPECT_EQ(getRootActual(bit->getIndex()), i) << "index i";
  const hldb::RefObj *const rhs = any_cast<hldb::RefObj>(as->getRhs());
  ASSERT_NE(rhs, nullptr) << "RHS rw.data[i*8+:8]";
  const hldb::IndexedRange *const range = getIndexedRangeOf(rhs->getActual(), nullptr, vpiPosIndexed);
  ASSERT_NE(range, nullptr) << "ascending indexed part-select (+:)";
  const hldb::Operation *const base = getOperation(range->getBaseExpr(), vpiMultOp);
  ASSERT_NE(base, nullptr) << "base i*8";
  EXPECT_EQ(getRootActual(getOperand(base, 0)), i);
  expectConstant(getOperand(base, 1), "8", "base");
  expectConstant(range->getWidthExpr(), "8", "width");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
