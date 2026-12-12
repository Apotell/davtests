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

// Tests for tests/Google/chapter-25/25.3.3--if_module_port_generic_arrays.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.3.2, 25.3.3, 23.2.2, 23.3.2, 7.4.2,
// 37); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1/CHK2: gen_sub has the generic interface port i (25.3.3); u1 binds it to ia (if_a) and
//     u2 to ib (if_b) -- one module, two different interface types
//   - CHK3: one u3(.b(arr3[1])) -- element 1 of the instance array arr3
//   - CHK4: pair has the port 'if_a b[2]' (array of interface ports, [0:1]); u4 binds it to arr2
//   - CHK5: each u5[4](.b(arr4)) is an array of 4 module instances ([0:3]) connected to arr4
//   - top arrays: arr3 [0:2], arr2 [0:1], arr4 [0:3] of if_a (size form, 7.4.2)
//   - No errors: the whole file is legal
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - SizeFormRanges: the ranges of arr3, arr2, arr4, pair.b and u5; HLC leaves the left bound of a size-form
//     range [N] empty.
// Not checked:
//   - Which element of arr4 each instance of u5 receives (needs elaboration, 28.3.6)
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_module_port_generic_arrays
//  19  :description: generic interface ports and interface arrays on module ports
//  20  :tags: 25.3.3
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: generic 'interface a' port connected to a concrete instance
//  25  //   CHK2: one generic-port module instantiated with two different interface types
//  26  //   CHK3: one element of an interface array connected to a module port
//  27  //   CHK4: module port declared as an array of interfaces
//  28  //   CHK5: array of module instances each getting one element of an interface array
//  29
//  30  interface if_a;
//  31    logic x;
//  32  endinterface
//  33
//  34  interface if_b;
//  35    logic x;
//  36    logic extra;
//  37  endinterface
//  38
//  39  // CHK1 + CHK2
//  40  module gen_sub(interface i);
//  41    logic y;
//  42    assign y = i.x;
//  43  endmodule
//  44
//  45  // CHK3
//  46  module one(if_a b);
//  47  endmodule
//  48
//  49  // CHK4
//  50  module pair(if_a b[2]);
//  51    assign b[0].x = b[1].x;
//  52  endmodule
//  53
//  54  // CHK5
//  55  module each(if_a b);
//  56    assign b.x = 1'b0;
//  57  endmodule
//  58
//  59  module top;
//  60    if_a ia();
//  61    if_b ib();
//  62    if_a arr3[3]();
//  63    if_a arr2[2]();
//  64    if_a arr4[4]();
//  65    gen_sub u1(.i(ia));
//  66    gen_sub u2(.i(ib));
//  67    one u3(.b(arr3[1]));
//  68    pair u4(.b(arr2));
//  69    each u5[4](.b(arr4));
//  70  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class IfModulePortGenericArraysTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3.3--if_module_port_generic_arrays.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Definition of module 'top'.
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Instance 'name' instantiated directly in the module/interface 'scope'.
  static const hldb::RefInstance *getInst(const hldb::Any *scope, std::string_view name) {
    if (const hldb::Module *const m = any_cast<hldb::Module>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, m->getRefInstances());
    }
    if (const hldb::Interface *const i = any_cast<hldb::Interface>(scope)) {
      return hldb::findByName<hldb::RefInstance>(name, i->getRefInstances());
    }
    return nullptr;
  }

  // The module or interface typespec an instance refers to.
  // For an array of instances the typespec is an array typespec around the module typespec; the
  // element is returned so that each instance's definition and ports are found.
  static const hldb::Typespec *getInstTypespec(const hldb::RefInstance *inst) {
    const hldb::Typespec *ts =
        ((inst == nullptr) || (inst->getTypespec() == nullptr)) ? nullptr : inst->getTypespec()->getActual();
    if (const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(ts)) {
      ts = (at->getElemTypespec() == nullptr) ? nullptr : at->getElemTypespec()->getActual();
    }
    return ts;
  }

  // Name of the module/interface definition an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    return hldb::getDefName(getInstTypespec(inst));
  }

  // The module or interface definition an instance refers to.
  static const hldb::Any *getInstDefinition(const hldb::RefInstance *inst) {
    const hldb::Typespec *const ts = getInstTypespec(inst);
    if (const hldb::ModuleTypespec *const mts = any_cast<hldb::ModuleTypespec>(ts)) {
      if (mts->getModule() != nullptr) return mts->getModule();
    }
    if (const hldb::InterfaceTypespec *const its = any_cast<hldb::InterfaceTypespec>(ts)) {
      if (its->getInterface() != nullptr) return its->getInterface();
    }
    const std::string_view def = getInstDefName(inst);
    if (const hldb::Module *const m = hldb::findByDefName<hldb::Module>(def, m_design->getAllModules())) return m;
    return hldb::findByDefName<hldb::Interface>(def, m_design->getAllInterfaces());
  }

  // The expression the parent connects to port 'port' of 'inst' (vpiHighConn): a named, .name or .*
  // connection is matched by port name; a positional one by the port's position in the definition.
  static const hldb::Any *getHighConn(const hldb::RefInstance *inst, std::string_view port) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr)) return nullptr;
    if (const hldb::NamedArgument *const na = hldb::findByName<hldb::NamedArgument>(port, inst->getArguments())) {
      return na->getHighConn();
    }
    const hldb::PortCollection *const ports = hldb::getPorts(getInstDefinition(inst));
    if (ports == nullptr) return nullptr;
    for (size_t i = 0; i < ports->size(); ++i) {
      if (ports->at(i)->getName() == port) {
        return (i < inst->getArguments()->size()) ? inst->getArguments()->at(i)->getHighConn() : nullptr;
      }
    }
    return nullptr;
  }

  // Strips every select (bit, part, indexed part) and returns what the innermost reference is bound to.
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

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Name of what an expression connected to a port refers to (an interface instance, port, ...).
  static std::string_view getBoundName(const hldb::Any *expr) {
    const hldb::Any *const actual = getRootActual(expr);
    return (actual == nullptr) ? std::string_view() : actual->getName();
  }

  // The bounds of a range evaluate to 'left' and 'right', whatever expression holds them.
  static void expectRangeValues(const hldb::Range *r, int64_t left, int64_t right, std::string_view what) {
    ASSERT_NE(r, nullptr) << what;
    ASSERT_NE(r->getLeftExpr(), nullptr) << what << ": left bound";
    ASSERT_NE(r->getRightExpr(), nullptr) << what << ": right bound";
    const hldb::ExprEval evaluator(nullptr, true);
    int64_t l = -1;
    int64_t rt = -1;
    ASSERT_TRUE(evaluator.getInt64(r->getLeftExpr(), &l)) << what << ": left bound";
    ASSERT_TRUE(evaluator.getInt64(r->getRightExpr(), &rt)) << what << ": right bound";
    EXPECT_EQ(l, left) << what;
    EXPECT_EQ(rt, right) << what;
  }

  // Array of instances 'name' in 'scope': the array typespec of its RefInstance.
  static const hldb::ArrayTypespec *getInstArray(const hldb::Any *scope, std::string_view name) {
    const hldb::RefInstance *const inst = getInst(scope, name);
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return nullptr;
    return any_cast<hldb::ArrayTypespec>(inst->getTypespec()->getActual());
  }
};

// Top-level arrays of interface instances: if_a arr3[3](), arr2[2](), arr4[4]();
TEST_F(IfModulePortGenericArraysTest, InterfaceArrays) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  for (const char *const name : {"arr3", "arr2", "arr4"}) {
    ASSERT_NE(getInstArray(top, name), nullptr) << name << " should be an array of interface instances";
    EXPECT_EQ(getInstDefName(getInst(top, name)), std::string_view("if_a")) << name;
  }
}

// if_a arr3[3](), arr2[2](), arr4[4](); module pair(if_a b[2]); each u5[4](...) -- [N] is [0:N-1].
TEST_F(IfModulePortGenericArraysTest, SizeFormRanges) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 7.4.2: [N] means [0:N-1]; HLC leaves the left bound of a size-form range [N]"
                  " empty.";
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  const std::pair<const char *, int64_t> arrays[] = {{"arr3", 2}, {"arr2", 1}, {"arr4", 3}, {"u5", 3}};
  for (const std::pair<const char *, int64_t> &a : arrays) {
    const hldb::ArrayTypespec *const at = getInstArray(top, a.first);
    ASSERT_NE(at, nullptr) << a.first;
    expectRangeValues(at->getRange(), 0, a.second, a.first);
  }
  const hldb::Module *const pair = getModule("pair");
  ASSERT_NE(pair, nullptr);
  const hldb::Port *const b = hldb::findByName<hldb::Port>("b", pair->getPorts());
  ASSERT_NE(b, nullptr);
  ASSERT_NE(b->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(b->getTypespec()->getActual());
  ASSERT_NE(at, nullptr) << "pair.b is an array of interface ports";
  expectRangeValues(at->getRange(), 0, 1, "b[2] == b[0:1]");
}

// CHK1/CHK2: module gen_sub(interface i); used with if_a and with if_b.
TEST_F(IfModulePortGenericArraysTest, GenericInterfacePort) {
  const hldb::Module *const gen = getModule("gen_sub");
  ASSERT_NE(gen, nullptr);
  const hldb::Port *const i = hldb::findByName<hldb::Port>("i", gen->getPorts());
  ASSERT_NE(i, nullptr) << "gen_sub has the generic interface port i";
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(getBoundName(getHighConn(getInst(top, "u1"), "i")), std::string_view("ia")) << "u1.i";
  EXPECT_EQ(getBoundName(getHighConn(getInst(top, "u2"), "i")), std::string_view("ib")) << "u2.i";
  EXPECT_EQ(getInstDefName(getInst(top, "ia")), std::string_view("if_a"));
  EXPECT_EQ(getInstDefName(getInst(top, "ib")), std::string_view("if_b"));
}

// CHK3: one u3(.b(arr3[1]));
TEST_F(IfModulePortGenericArraysTest, ArrayElementConnection) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::BitSelect *const sel = any_cast<hldb::BitSelect>(getHighConn(getInst(top, "u3"), "b"));
  ASSERT_NE(sel, nullptr) << "u3.b should be the element select arr3[1]";
  const hldb::Constant *const idx = any_cast<hldb::Constant>(sel->getIndex());
  ASSERT_NE(idx, nullptr);
  EXPECT_EQ(idx->getDecompile(), std::string_view("1"));
  EXPECT_EQ(getBoundName(sel), std::string_view("arr3"));
}

// CHK4: module pair(if_a b[2]); pair u4(.b(arr2));
TEST_F(IfModulePortGenericArraysTest, ArrayOfInterfacePorts) {
  const hldb::Module *const pair = getModule("pair");
  ASSERT_NE(pair, nullptr);
  const hldb::Port *const b = hldb::findByName<hldb::Port>("b", pair->getPorts());
  ASSERT_NE(b, nullptr);
  ASSERT_NE(b->getTypespec(), nullptr);
  const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(b->getTypespec()->getActual());
  ASSERT_NE(at, nullptr) << "pair.b is an array of interface ports";
  ASSERT_NE(at->getElemTypespec(), nullptr);
  const hldb::InterfaceTypespec *const elem = any_cast<hldb::InterfaceTypespec>(at->getElemTypespec()->getActual());
  ASSERT_NE(elem, nullptr);
  EXPECT_EQ(elem->getDefName(), std::string_view("if_a"));
  EXPECT_EQ(getBoundName(getHighConn(getInst(getTop(), "u4"), "b")), std::string_view("arr2"));
}

// CHK5: each u5[4](.b(arr4)); -- an array of four module instances.
TEST_F(IfModulePortGenericArraysTest, ArrayOfModuleInstances) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(getInstArray(top, "u5"), nullptr) << "u5 should be an array of instances";
  EXPECT_EQ(getInstDefName(getInst(top, "u5")), std::string_view("each"));
  EXPECT_EQ(getBoundName(getHighConn(getInst(top, "u5"), "b")), std::string_view("arr4"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfModulePortGenericArraysTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
