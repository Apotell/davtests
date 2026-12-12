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

// Tests for tests/InterfaceElab/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (definitions as written, RefInstance for instances, no elaboration).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - REG_BUS: 'parameter int ADDR_WIDTH = -1' (unary minus of 1, 11.4.3) in the parameter port list
//     (not local); input clk_i is a logic net; 'logic [ADDR_WIDTH-1:0] addr' is a variable
//   - Modport out exports addr as output (25.5)
//   - apb_to_reg: port reg_o is an interface port of REG_BUS restricted to modport out
//   - peripherals: reg_bus is an instance of REG_BUS with the named override .ADDR_WIDTH(32)
//   - The ordered connection (clk_i) names an undeclared identifier in a port connection, which
//     implicitly declares a scalar net clk_i in peripherals (6.10). HLC builds the model as written
//     and leaves the creation of implicit nets to elaboration: the connection is a reference named
//     clk_i bound to nothing, and peripherals declares no net or variable clk_i
//   - 'apb_to_reg i_apb_to_reg (.reg_o( reg_bus))' connects the interface instance to the modport port
//   - testharness: instance i_peripherals of peripherals
//   - No errors
// Not checked:
//   - The width of addr in the default REG_BUS (ADDR_WIDTH-1 = -2 gives [-2:0], a legal 3-bit range)
//     and in reg_bus (32 bits): elaboration
//
// Source under test (line numbers match the .sv file):
//    1
//    2  interface REG_BUS #(
//    3    /// The width of the address.
//    4    parameter int ADDR_WIDTH = -1
//    5  )(
//    6    input logic clk_i
//    7  );
//    8
//    9    logic [ADDR_WIDTH-1:0]   addr;
//   10
//   11    modport out (output addr);
//   12
//   13  endinterface
//   14
//   15  module apb_to_reg (
//   16    REG_BUS.out  reg_o
//   17  );
//   18
//   19  endmodule
//   20
//   21  module peripherals ();
//   22
//   23     REG_BUS #(
//   24          .ADDR_WIDTH ( 32 )
//   25      ) reg_bus (clk_i);
//   26
//   27  apb_to_reg i_apb_to_reg (.reg_o( reg_bus));
//   28
//   29  endmodule
//   30
//   31
//   32  module testharness();
//   33
//   34    peripherals  i_peripherals ();
//   35
//   36  endmodule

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

class InterfaceElabTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "InterfaceElab.hlc"}); }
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

// interface REG_BUS #( parameter int ADDR_WIDTH = -1 )( input logic clk_i ); logic [ADDR_WIDTH-1:0] addr;
TEST_F(InterfaceElabTest, InterfaceDeclarations) {
  const hldb::Interface *const itf = getInterface("REG_BUS");
  ASSERT_NE(itf, nullptr) << "REG_BUS";
  const hldb::Parameter *const p = getParam(itf, "ADDR_WIDTH");
  ASSERT_NE(p, nullptr) << "ADDR_WIDTH";
  EXPECT_FALSE(p->getLocalParam());
  expectInt(getTypeOf(p->getTypespec()), true, "ADDR_WIDTH");
  const hldb::Operation *const neg = getOperation(p->getExpr(), vpiMinusOp);
  ASSERT_NE(neg, nullptr) << "-1 is a unary minus";
  expectConstant(getOperand(neg, 0), "1", "operand");
  const hldb::Port *const clk = getPort(itf, "clk_i");
  ASSERT_NE(clk, nullptr);
  EXPECT_EQ(clk->getDirection(), vpiInput);
  ASSERT_NE(getNet(itf, "clk_i"), nullptr) << "input logic clk_i is a net";
  const hldb::Variable *const addr = getVar(itf, "addr");
  ASSERT_NE(addr, nullptr) << "addr";
  const hldb::LogicTypespec *const lt = any_cast<hldb::LogicTypespec>(getTypeOf(addr->getTypespec()));
  ASSERT_NE(lt, nullptr);
  ASSERT_NE(lt->getRanges(), nullptr);
  ASSERT_EQ(lt->getRanges()->size(), 1u);
  const hldb::Operation *const left = getOperation(lt->getRanges()->at(0)->getLeftExpr(), vpiSubOp);
  ASSERT_NE(left, nullptr) << "ADDR_WIDTH-1";
  EXPECT_EQ(getRootActual(getOperand(left, 0)), p);
  const hldb::Modport *const out = getModport(itf, "out");
  ASSERT_NE(out, nullptr) << "modport out";
  ASSERT_NE(out->getIODecls(), nullptr);
  ASSERT_EQ(out->getIODecls()->size(), 1u);
  EXPECT_EQ(out->getIODecls()->at(0)->getName(), std::string_view("addr"));
  EXPECT_EQ(out->getIODecls()->at(0)->getDirection(), vpiOutput);
}

// module apb_to_reg ( REG_BUS.out reg_o );
TEST_F(InterfaceElabTest, ModportPort) {
  const hldb::Module *const m = getModule("apb_to_reg");
  ASSERT_NE(m, nullptr) << "apb_to_reg";
  const hldb::Port *const p = getPort(m, "reg_o");
  ASSERT_NE(p, nullptr) << "reg_o";
  const hldb::InterfaceTypespec *const ts = any_cast<hldb::InterfaceTypespec>(getTypeOf(p->getTypespec()));
  ASSERT_NE(ts, nullptr) << "an interface port";
  ASSERT_NE(ts->getInterface(), nullptr);
  EXPECT_EQ(hldb::getDefName(ts->getInterface()), std::string_view("REG_BUS"));
  ASSERT_NE(ts->getModport(), nullptr) << "restricted to a modport";
  EXPECT_EQ(ts->getModport()->getName(), std::string_view("out"));
}

// REG_BUS #( .ADDR_WIDTH ( 32 ) ) reg_bus (clk_i);
TEST_F(InterfaceElabTest, OverrideAndImplicitNet) {
  const hldb::Module *const m = getModule("peripherals");
  ASSERT_NE(m, nullptr) << "peripherals";
  const hldb::RefInstance *const bus = getRefInst(m, "reg_bus");
  ASSERT_NE(bus, nullptr) << "reg_bus";
  EXPECT_EQ(getInstDefName(bus), std::string_view("REG_BUS"));
  const hldb::ParamAssign *const pa = getParamAssign(bus, "ADDR_WIDTH");
  ASSERT_NE(pa, nullptr) << ".ADDR_WIDTH(32)";
  EXPECT_TRUE(pa->getConnByName());
  expectConstant(pa->getRhs(), "32", "override");
  ASSERT_NE(bus->getArguments(), nullptr);
  ASSERT_EQ(bus->getArguments()->size(), 1u);
  EXPECT_FALSE(bus->getArguments()->at(0)->getConnByName()) << "ordered";
  // clk_i is declared implicitly by the port connection (6.10); the implicit net is created by
  // elaboration, so the model holds only the reference, unbound.
  EXPECT_EQ(getNet(m, "clk_i"), nullptr) << "no net is created for the implicit clk_i";
  EXPECT_EQ(getVar(m, "clk_i"), nullptr) << "clk_i is not a variable";
  const hldb::RefObj *const clk = any_cast<hldb::RefObj>(bus->getArguments()->at(0)->getHighConn());
  ASSERT_NE(clk, nullptr) << "the connection is a reference";
  EXPECT_EQ(clk->getName(), std::string_view("clk_i"));
  EXPECT_EQ(clk->getActual(), nullptr) << "the implicit net does not exist before elaboration";
}

// apb_to_reg i_apb_to_reg (.reg_o( reg_bus)); peripherals i_peripherals ();
TEST_F(InterfaceElabTest, InterfaceInstanceConnection) {
  const hldb::Module *const m = getModule("peripherals");
  ASSERT_NE(m, nullptr);
  const hldb::RefInstance *const i = getRefInst(m, "i_apb_to_reg");
  ASSERT_NE(i, nullptr) << "i_apb_to_reg";
  EXPECT_EQ(getInstDefName(i), std::string_view("apb_to_reg"));
  ASSERT_NE(i->getArguments(), nullptr);
  ASSERT_EQ(i->getArguments()->size(), 1u);
  EXPECT_EQ(i->getArguments()->at(0)->getLowConn()->getName(), std::string_view("reg_o"));
  EXPECT_EQ(getRootActual(i->getArguments()->at(0)->getHighConn()), getRefInst(m, "reg_bus"));
  const hldb::RefInstance *const p = getRefInst(getModule("testharness"), "i_peripherals");
  ASSERT_NE(p, nullptr) << "i_peripherals";
  EXPECT_EQ(getInstDefName(p), std::string_view("peripherals"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(InterfaceElabTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
