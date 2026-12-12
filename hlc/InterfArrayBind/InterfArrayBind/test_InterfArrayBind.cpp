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

// Tests for tests/InterfArrayBind/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - io_bus_interface: 'logic write_en' is a variable
//   - soc_tb: NUM_PERIPHERALS is a local parameter with value 2
//   - io_bus_source is a variable of an anonymous enum (6.19) whose base type is
//     logic [$clog2(NUM_PERIPHERALS) - 1:0]; its only name IO_ONES has the implicit value 0 (6.19:
//     the first name without a value is 0)
//   - 'io_bus_interface peripheral_io_bus[NUM_PERIPHERALS - 1:0]()': an array of interface instances
//     (25.3, 23.3.3.5) with range [NUM_PERIPHERALS-1:0], element type io_bus_interface
//   - 'assign peripheral_io_bus[IO_ONES].write_en = 32'hffffffff': the hierarchical name resolves
//     to write_en of io_bus_interface (25.3)
//   - The loop generate (27.4) io_idx < NUM_PERIPHERALS with block io_gen holding
//     'assign peripheral_io_bus[io_idx].write_en = 1', which resolves to the same variable
// Not checked:
//   - Two continuous assignments drive peripheral_io_bus[0].write_en (IO_ONES = 0 and io_idx = 0):
//     multiple continuous drivers of a variable are an error (6.5), found only at elaboration
//   - Whether the program as a whole compiles without errors (because of the item above)
//
// Source under test (line numbers match the .sv file):
//    1  interface io_bus_interface;
//    2      logic write_en;
//    3
//    4  endinterface
//    5
//    6  module soc_tb();
//    7
//    8      localparam NUM_PERIPHERALS = 2;
//    9
//   10      enum logic[$clog2(NUM_PERIPHERALS) - 1:0] {
//   11        IO_ONES
//   12      } io_bus_source;
//   13
//   14      io_bus_interface peripheral_io_bus[NUM_PERIPHERALS - 1:0]();
//   15
//   16      assign peripheral_io_bus[IO_ONES].write_en = 32'hffffffff;
//   17
//   18      genvar io_idx;
//   19      generate
//   20          for (io_idx = 0; io_idx <  NUM_PERIPHERALS; io_idx++)
//   21          begin : io_gen
//   22              assign peripheral_io_bus[io_idx].write_en = 1;
//   23          end
//   24      endgenerate
//   25
//   26  endmodule
//   27

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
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

class InterfArrayBindTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "InterfArrayBind.hlc"}); }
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

// interface io_bus_interface; logic write_en; endinterface
TEST_F(InterfArrayBindTest, InterfaceVariable) {
  const hldb::Interface *const itf = getInterface("io_bus_interface");
  ASSERT_NE(itf, nullptr) << "io_bus_interface";
  const hldb::Variable *const v = getVar(itf, "write_en");
  ASSERT_NE(v, nullptr) << "write_en is a variable";
  expectLogic(getTypeOf(v->getTypespec()), "", "", "write_en");
}

// localparam NUM_PERIPHERALS = 2;
TEST_F(InterfArrayBindTest, LocalParameter) {
  const hldb::Module *const tb = getModule("soc_tb");
  ASSERT_NE(tb, nullptr) << "soc_tb";
  const hldb::Parameter *const p = getParam(tb, "NUM_PERIPHERALS");
  ASSERT_NE(p, nullptr) << "NUM_PERIPHERALS";
  EXPECT_TRUE(p->getLocalParam());
  expectConstant(p->getExpr(), "2", "NUM_PERIPHERALS");
}

// enum logic[$clog2(NUM_PERIPHERALS) - 1:0] { IO_ONES } io_bus_source;
TEST_F(InterfArrayBindTest, AnonymousEnumVariable) {
  const hldb::Module *const tb = getModule("soc_tb");
  ASSERT_NE(tb, nullptr);
  const hldb::Variable *const v = getVar(tb, "io_bus_source");
  ASSERT_NE(v, nullptr) << "io_bus_source";
  const hldb::EnumTypespec *const et = any_cast<hldb::EnumTypespec>(getTypeOf(v->getTypespec()));
  ASSERT_NE(et, nullptr) << "an enum variable";
  const hldb::Enum *const en = et->getEnum();
  ASSERT_NE(en, nullptr);
  const hldb::LogicTypespec *const base = any_cast<hldb::LogicTypespec>(getTypeOf(en->getBaseTypespec()));
  ASSERT_NE(base, nullptr) << "base type logic";
  ASSERT_NE(base->getRanges(), nullptr);
  ASSERT_EQ(base->getRanges()->size(), 1u);
  const hldb::Operation *const left = getOperation(base->getRanges()->at(0)->getLeftExpr(), vpiSubOp);
  ASSERT_NE(left, nullptr) << "$clog2(NUM_PERIPHERALS) - 1";
  const hldb::SysFuncCall *const clog2 = any_cast<hldb::SysFuncCall>(getOperand(left, 0));
  ASSERT_NE(clog2, nullptr);
  EXPECT_EQ(clog2->getName(), std::string_view("$clog2"));
  EXPECT_EQ(getRootActual(getCallArg(clog2, 0)), getParam(tb, "NUM_PERIPHERALS"));
  expectConstant(getOperand(left, 1), "1", "left bound");
  expectConstant(base->getRanges()->at(0)->getRightExpr(), "0", "right bound");
  ASSERT_NE(en->getEnumConsts(), nullptr);
  ASSERT_EQ(en->getEnumConsts()->size(), 1u);
  EXPECT_EQ(en->getEnumConsts()->at(0)->getName(), std::string_view("IO_ONES"));
  if (m_design->getElaborated()) {
    uint64_t value = 1;
    EXPECT_TRUE(getUnsignedValue(en->getEnumConsts()->at(0)->getValue(), &value)) << "IO_ONES has a value";
    EXPECT_EQ(value, 0u) << "the first enum name defaults to 0";
  }
}

// io_bus_interface peripheral_io_bus[NUM_PERIPHERALS - 1:0]();
TEST_F(InterfArrayBindTest, InterfaceInstanceArray) {
  const hldb::Module *const tb = getModule("soc_tb");
  ASSERT_NE(tb, nullptr);
  const hldb::RefInstance *const bus = getRefInst(tb, "peripheral_io_bus");
  ASSERT_NE(bus, nullptr) << "peripheral_io_bus";
  ASSERT_NE(bus->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const arr = any_cast<hldb::ArrayTypespec>(bus->getTypespec()->getActual());
  ASSERT_NE(arr, nullptr) << "an array of instances";
  ASSERT_NE(arr->getRange(), nullptr);
  const hldb::Operation *const left = getOperation(arr->getRange()->getLeftExpr(), vpiSubOp);
  ASSERT_NE(left, nullptr) << "NUM_PERIPHERALS - 1";
  EXPECT_EQ(getRootActual(getOperand(left, 0)), getParam(tb, "NUM_PERIPHERALS"));
  expectConstant(arr->getRange()->getRightExpr(), "0", "right bound");
  const hldb::InterfaceTypespec *const elem = any_cast<hldb::InterfaceTypespec>(getTypeOf(arr->getElemTypespec()));
  ASSERT_NE(elem, nullptr) << "element is an interface";
  EXPECT_EQ(elem->getInterface(), getInterface("io_bus_interface"));
}

// assign peripheral_io_bus[IO_ONES].write_en = 32'hffffffff;
TEST_F(InterfArrayBindTest, AssignThroughArrayElement) {
  const hldb::Module *const tb = getModule("soc_tb");
  ASSERT_NE(tb, nullptr);
  const hldb::ContAssign *const ca = getContAssign(tb, 0);
  ASSERT_NE(ca, nullptr) << "module-level assignment";
  EXPECT_EQ(getRootActual(ca->getLhs()), getVar(getInterface("io_bus_interface"), "write_en"))
      << "-> write_en of io_bus_interface";
  expectConstant(ca->getRhs(), "32'hffffffff", "RHS");
}

// for (io_idx = 0; io_idx < NUM_PERIPHERALS; io_idx++) begin : io_gen assign ...write_en = 1; end
TEST_F(InterfArrayBindTest, AssignInLoopGenerate) {
  const hldb::Module *const tb = getModule("soc_tb");
  ASSERT_NE(tb, nullptr);
  const std::vector<const hldb::GenFor *> loops = findGenerates<hldb::GenFor>(tb->getGenStmts());
  ASSERT_EQ(loops.size(), 1u) << "one loop generate";
  const hldb::Operation *const cond = getOperation(loops[0]->getCondition(), vpiLtOp);
  ASSERT_NE(cond, nullptr) << "io_idx < NUM_PERIPHERALS";
  EXPECT_EQ(getRootActual(getOperand(cond, 1)), getParam(tb, "NUM_PERIPHERALS"));
  EXPECT_EQ(loops[0]->getStmt()->getName(), std::string_view("io_gen"));
  const std::vector<const hldb::ContAssign *> assigns = getBlockAssigns(loops[0]->getStmt());
  ASSERT_EQ(assigns.size(), 1u);
  EXPECT_EQ(getRootActual(assigns[0]->getLhs()), getVar(getInterface("io_bus_interface"), "write_en"));
  expectConstant(assigns[0]->getRhs(), "1", "RHS");
}

// IEEE 1800-2023 Sec 10.7: assigning 32'hffffffff to the 1-bit write_en truncates the right-hand
// side; HLC warns about it.
TEST_F(InterfArrayBindTest, TruncatedAssignmentIsReported) {
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, "write_en", 16, 50), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
