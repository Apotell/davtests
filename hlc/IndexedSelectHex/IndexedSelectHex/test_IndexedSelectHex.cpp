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

// Tests for tests/IndexedSelectHex/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - prim_pad_wrapper_pkg: enum pad_type_e with base logic [2:0], A = 3'h0, B = 3'h1 (6.19); end label
//   - pinmux_pkg: wildcard import of prim_pad_wrapper_pkg (26.3); NDioPads int 4 (local, 6.20.1)
//   - target_cfg_t: packed struct (7.2.1) whose member dio_pad_type is a packed array
//     [NDioPads-1:0] of pad_type_e (7.4.1: an enum may be the element of a packed array)
//   - DefaultTargetCfg: of type target_cfg_t; its value is an assignment pattern (10.9.2) with one
//     member:value item, member dio_pad_type -> the struct member, value {NDioPads{B}} where
//     NDioPads -> package parameter and B -> enum name B
//   - pinmux_pkg end label 'pinmux_pkg'
//   - prim_generic_pad_attr: PadType of type pad_type_e, default A -> enum name A; if generate
//     (27.5) with condition PadType == B and block gen_assign holding 'assign a = 1' (a -> output
//     port variable); end label
//   - prim_pad_attr: if (1) block gen_generic holds instance u_impl_generic of prim_generic_pad_attr
//     with parameter override .PadType(PadType) bound to prim_pad_attr's PadType, port .a(b)
//   - top: TargetCfg of type target_cfg_t with default DefaultTargetCfg -> package parameter; loop
//     generate k < NDioPads (k genvar, NDioPads from the import) with block gen_dio_attr holding
//     u_prim_pad_attr whose override .PadType(TargetCfg.dio_pad_type[k]) selects element k of the
//     struct member, and port .b(o)
//   - No errors
// Not checked:
//   - Evaluated parameter values per loop iteration (PadType = B in each instance): elaboration
//   - Which branch of the if generates is taken: elaboration
//
// Source under test (line numbers match the .sv file):
//    1  package prim_pad_wrapper_pkg;
//    2     typedef enum  logic [2:0] {
//    3        A = 3'h0,
//    4        B = 3'h1
//    5     } pad_type_e;
//    6  endpackage : prim_pad_wrapper_pkg
//    7
//    8  package pinmux_pkg;
//    9     import prim_pad_wrapper_pkg::*;
//   10
//   11     parameter int NDioPads = 4;
//   12
//   13     typedef struct packed {
//   14        pad_type_e [NDioPads-1:0] dio_pad_type;
//   15     } target_cfg_t;
//   16
//   17     parameter target_cfg_t DefaultTargetCfg = '{
//   18        dio_pad_type: {NDioPads{B}}
//   19     };
//   20  endpackage : pinmux_pkg
//   21
//   22
//   23  module prim_generic_pad_attr(output int a);
//   24     import prim_pad_wrapper_pkg::*;
//   25     parameter pad_type_e PadType = A;
//   26     if (PadType == B) begin : gen_assign
//   27        assign a = 1;
//   28     end
//   29  endmodule : prim_generic_pad_attr
//   30
//   31
//   32  module prim_pad_attr(output int b);
//   33     import prim_pad_wrapper_pkg::*;
//   34     parameter pad_type_e PadType = A;
//   35
//   36     if (1) begin : gen_generic
//   37        prim_generic_pad_attr #(
//   38           .PadType(PadType)
//   39        ) u_impl_generic(.a(b));
//   40     end
//   41
//   42  endmodule
//   43
//   44  module top(output int o);
//   45     import pinmux_pkg::*;
//   46     parameter target_cfg_t TargetCfg = DefaultTargetCfg;
//   47
//   48    for (genvar k = 0; k < NDioPads; k++) begin : gen_dio_attr
//   49       prim_pad_attr #(
//   50          .PadType(TargetCfg.dio_pad_type[k])
//   51       ) u_prim_pad_attr(.b(o));
//   52    end
//   53  endmodule
//   54
//   55
//   56
//   57
//   58

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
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
#include <hldb/tagged_pattern.h>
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

class IndexedSelectHexTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IndexedSelectHex.hlc"}); }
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
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) return g->getStmts();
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

// typedef enum logic [2:0] { A = 3'h0, B = 3'h1 } pad_type_e;
TEST_F(IndexedSelectHexTest, EnumWithHexValues) {
  const hldb::Package *const pkg = getPackage("prim_pad_wrapper_pkg");
  ASSERT_NE(pkg, nullptr) << "prim_pad_wrapper_pkg";
  EXPECT_EQ(pkg->getEndLabel(), std::string_view("prim_pad_wrapper_pkg")) << "end label";
  const hldb::Enum *const en = getEnum(getTypedef(pkg, "pad_type_e"));
  ASSERT_NE(en, nullptr) << "pad_type_e is an enum";
  expectLogic(getTypeOf(en->getBaseTypespec()), "2", "0", "base type");
  ASSERT_NE(en->getEnumConsts(), nullptr);
  ASSERT_EQ(en->getEnumConsts()->size(), 2u);
  EXPECT_EQ(en->getEnumConsts()->at(0)->getName(), std::string_view("A"));
  expectConstant(en->getEnumConsts()->at(0)->getValue(), "3'h0", "A");
  EXPECT_EQ(en->getEnumConsts()->at(1)->getName(), std::string_view("B"));
  expectConstant(en->getEnumConsts()->at(1)->getValue(), "3'h1", "B");
}

// typedef struct packed { pad_type_e [NDioPads-1:0] dio_pad_type; } target_cfg_t;
TEST_F(IndexedSelectHexTest, PackedArrayOfEnumMember) {
  const hldb::Package *const pkg = getPackage("pinmux_pkg");
  ASSERT_NE(pkg, nullptr) << "pinmux_pkg";
  EXPECT_EQ(pkg->getEndLabel(), std::string_view("pinmux_pkg")) << "end label";
  const hldb::PackageImport *const imp = getImport(pkg, "prim_pad_wrapper_pkg");
  ASSERT_NE(imp, nullptr) << "import prim_pad_wrapper_pkg::*";
  ASSERT_FALSE(imp->getItem().empty());
  EXPECT_EQ(imp->getItem(), std::string_view("*")) << "wildcard";
  const hldb::Parameter *const n = getParam(pkg, "NDioPads");
  ASSERT_NE(n, nullptr) << "NDioPads";
  EXPECT_TRUE(n->getLocalParam()) << "parameter in a package is local";
  expectInt(getTypeOf(n->getTypespec()), true, "NDioPads");
  expectConstant(n->getExpr(), "4", "NDioPads");

  const hldb::Struct *const st = getStruct(getTypedef(pkg, "target_cfg_t"));
  ASSERT_NE(st, nullptr) << "target_cfg_t";
  EXPECT_TRUE(st->getPacked()) << "struct packed";
  ASSERT_NE(st->getMembers(), nullptr);
  ASSERT_EQ(st->getMembers()->size(), 1u);
  const hldb::TypespecMember *const m = st->getMembers()->at(0);
  EXPECT_EQ(m->getName(), std::string_view("dio_pad_type"));
  const hldb::ArrayTypespec *const arr = any_cast<hldb::ArrayTypespec>(getTypeOf(m->getTypespec()));
  ASSERT_NE(arr, nullptr) << "packed array of pad_type_e";
  EXPECT_TRUE(arr->getPacked()) << "packed dimension";
  ASSERT_NE(arr->getRange(), nullptr);
  const hldb::Operation *const left = getOperation(arr->getRange()->getLeftExpr(), vpiSubOp);
  ASSERT_NE(left, nullptr) << "left bound NDioPads-1";
  EXPECT_EQ(getRootActual(getOperand(left, 0)), n) << "NDioPads -> package parameter";
  expectConstant(arr->getRange()->getRightExpr(), "0", "right bound");
  const hldb::TypedefTypespec *const elem = any_cast<hldb::TypedefTypespec>(getTypeOf(arr->getElemTypespec()));
  ASSERT_NE(elem, nullptr) << "element type pad_type_e";
  EXPECT_EQ(elem->getTypedef(), getTypedef(getPackage("prim_pad_wrapper_pkg"), "pad_type_e"))
      << "imported from prim_pad_wrapper_pkg";
}

// parameter target_cfg_t DefaultTargetCfg = '{ dio_pad_type: {NDioPads{B}} };
TEST_F(IndexedSelectHexTest, AssignmentPatternWithMemberKey) {
  const hldb::Package *const pkg = getPackage("pinmux_pkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Parameter *const p = getParam(pkg, "DefaultTargetCfg");
  ASSERT_NE(p, nullptr) << "DefaultTargetCfg";
  const hldb::TypedefTypespec *const ts = any_cast<hldb::TypedefTypespec>(getTypeOf(p->getTypespec()));
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getTypedef(), getTypedef(pkg, "target_cfg_t"));
  const hldb::Operation *const pat = getOperation(p->getExpr(), vpiAssignmentPatternOp);
  ASSERT_NE(pat, nullptr) << "assignment pattern";
  ASSERT_EQ(pat->getOperands()->size(), 1u) << "one member:value item";
  const hldb::TaggedPattern *const item = any_cast<hldb::TaggedPattern>(getOperand(pat, 0));
  ASSERT_NE(item, nullptr) << "dio_pad_type: ...";
  const hldb::RefObj *const tag = any_cast<hldb::RefObj>(item->getTag());
  ASSERT_NE(tag, nullptr) << "member key";
  EXPECT_EQ(tag->getActual(), getStruct(getTypedef(pkg, "target_cfg_t"))->getMembers()->at(0))
      << "key -> struct member dio_pad_type";
  const hldb::Operation *const repl = getOperation(item->getPattern(), vpiMultiConcatOp);
  ASSERT_NE(repl, nullptr) << "{NDioPads{B}}";
  EXPECT_EQ(getRootActual(getOperand(repl, 0)), getParam(pkg, "NDioPads"));
  const hldb::Operation *const cat = getOperation(getOperand(repl, 1), vpiConcatOp);
  ASSERT_NE(cat, nullptr);
  ASSERT_EQ(cat->getOperands()->size(), 1u);
  EXPECT_EQ(getRootActual(getOperand(cat, 0)),
            getEnumConst(getEnum(getTypedef(getPackage("prim_pad_wrapper_pkg"), "pad_type_e")), "B"))
      << "B -> enum name";
}

// module prim_generic_pad_attr: parameter pad_type_e PadType = A; if (PadType == B) begin : gen_assign ...
TEST_F(IndexedSelectHexTest, IfGenerateOnEnumParameter) {
  const hldb::Module *const m = getModule("prim_generic_pad_attr");
  ASSERT_NE(m, nullptr) << "prim_generic_pad_attr";
  EXPECT_EQ(m->getEndLabel(), std::string_view("prim_generic_pad_attr")) << "end label";
  const hldb::Enum *const en = getEnum(getTypedef(getPackage("prim_pad_wrapper_pkg"), "pad_type_e"));
  const hldb::Parameter *const p = getParam(m, "PadType");
  ASSERT_NE(p, nullptr) << "PadType";
  EXPECT_EQ(getTypeOf(p->getTypespec())->getName(), std::string_view("pad_type_e"));
  EXPECT_EQ(getRootActual(p->getExpr()), getEnumConst(en, "A")) << "default A -> enum name";
  const std::vector<const hldb::GenIf *> gens = findGenerates<hldb::GenIf>(m->getGenStmts());
  ASSERT_EQ(gens.size(), 1u) << "one if generate";
  const hldb::Operation *const cond = getOperation(gens[0]->getCondition(), vpiEqOp);
  ASSERT_NE(cond, nullptr) << "PadType == B";
  EXPECT_EQ(getRootActual(getOperand(cond, 0)), p);
  EXPECT_EQ(getRootActual(getOperand(cond, 1)), getEnumConst(en, "B"));
  EXPECT_EQ(gens[0]->getStmt()->getName(), std::string_view("gen_assign"));
  const std::vector<const hldb::ContAssign *> assigns = getBlockAssigns(gens[0]->getStmt());
  ASSERT_EQ(assigns.size(), 1u) << "assign a = 1";
  EXPECT_EQ(getRootActual(assigns[0]->getLhs()), getVar(m, "a")) << "a -> output int port variable";
  expectConstant(assigns[0]->getRhs(), "1", "RHS");
}

// if (1) begin : gen_generic prim_generic_pad_attr #(.PadType(PadType)) u_impl_generic(.a(b)); end
TEST_F(IndexedSelectHexTest, OverrideWithOwnParameter) {
  const hldb::Module *const m = getModule("prim_pad_attr");
  ASSERT_NE(m, nullptr) << "prim_pad_attr";
  const std::vector<const hldb::GenIf *> gens = findGenerates<hldb::GenIf>(m->getGenStmts());
  ASSERT_EQ(gens.size(), 1u) << "if (1)";
  expectConstant(gens[0]->getCondition(), "1", "condition");
  EXPECT_EQ(gens[0]->getStmt()->getName(), std::string_view("gen_generic"));
  std::vector<const hldb::RefInstance *> insts;
  collectInstances(gens[0]->getStmt(), &insts);
  ASSERT_EQ(insts.size(), 1u);
  EXPECT_EQ(insts[0]->getName(), std::string_view("u_impl_generic"));
  EXPECT_EQ(getInstDefName(insts[0]), std::string_view("prim_generic_pad_attr"));
  const hldb::ParamAssign *const pa = getParamAssign(insts[0], "PadType");
  ASSERT_NE(pa, nullptr) << ".PadType(...)";
  EXPECT_TRUE(pa->getConnByName()) << "named override";
  EXPECT_EQ(getRootActual(pa->getRhs()), getParam(m, "PadType")) << "value -> prim_pad_attr's PadType";
  ASSERT_NE(insts[0]->getArguments(), nullptr);
  ASSERT_EQ(insts[0]->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg = insts[0]->getArguments()->at(0);
  EXPECT_EQ(arg->getLowConn()->getName(), std::string_view("a"));
  EXPECT_EQ(getRootActual(arg->getHighConn()), getVar(m, "b")) << ".a(b)";
}

// for (genvar k = 0; k < NDioPads; k++) begin : gen_dio_attr prim_pad_attr #(.PadType(TargetCfg.dio_pad_type[k])) ...
TEST_F(IndexedSelectHexTest, OverrideWithStructMemberSelect) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "top";
  const hldb::Package *const pkg = getPackage("pinmux_pkg");
  const hldb::Parameter *const cfg = getParam(top, "TargetCfg");
  ASSERT_NE(cfg, nullptr) << "TargetCfg";
  EXPECT_EQ(getTypeOf(cfg->getTypespec())->getName(), std::string_view("target_cfg_t"));
  EXPECT_EQ(getRootActual(cfg->getExpr()), getParam(pkg, "DefaultTargetCfg")) << "default -> package parameter";
  const std::vector<const hldb::GenFor *> loops = findGenerates<hldb::GenFor>(top->getGenStmts());
  ASSERT_EQ(loops.size(), 1u) << "one loop generate";
  const hldb::Operation *const cond = getOperation(loops[0]->getCondition(), vpiLtOp);
  ASSERT_NE(cond, nullptr) << "k < NDioPads";
  EXPECT_EQ(getRootActual(getOperand(cond, 1)), getParam(pkg, "NDioPads")) << "NDioPads -> imported";
  EXPECT_EQ(loops[0]->getStmt()->getName(), std::string_view("gen_dio_attr"));
  std::vector<const hldb::RefInstance *> insts;
  collectInstances(loops[0]->getStmt(), &insts);
  ASSERT_EQ(insts.size(), 1u);
  EXPECT_EQ(insts[0]->getName(), std::string_view("u_prim_pad_attr"));
  EXPECT_EQ(getInstDefName(insts[0]), std::string_view("prim_pad_attr"));
  const hldb::ParamAssign *const pa = getParamAssign(insts[0], "PadType");
  ASSERT_NE(pa, nullptr) << ".PadType(...)";
  const hldb::RefObj *const val = any_cast<hldb::RefObj>(pa->getRhs());
  ASSERT_NE(val, nullptr) << "TargetCfg.dio_pad_type[k]";
  const hldb::BitSelect *const bs = any_cast<hldb::BitSelect>(val->getActual());
  ASSERT_NE(bs, nullptr) << "element k of member dio_pad_type";
  EXPECT_EQ(getRootActual(bs->getIndex())->getName(), std::string_view("k")) << "index genvar k";
  ASSERT_NE(insts[0]->getArguments(), nullptr);
  ASSERT_EQ(insts[0]->getArguments()->size(), 1u);
  EXPECT_EQ(insts[0]->getArguments()->at(0)->getLowConn()->getName(), std::string_view("b"));
  EXPECT_EQ(getRootActual(insts[0]->getArguments()->at(0)->getHighConn()), getVar(top, "o")) << ".b(o)";
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IndexedSelectHexTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
