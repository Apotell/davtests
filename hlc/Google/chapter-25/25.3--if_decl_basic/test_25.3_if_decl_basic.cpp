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

// Tests for tests/Google/chapter-25/25.3--if_decl_basic.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.3.2, 25.3.3, 23.2.2, 23.3.2, 7.4.2,
// 37); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - CHK1: c1_if exists and has no ports
//   - CHK2: c2_if() exists and has one null port: no name, no low connection (37.14 details 8, 10, 11 --
//     "module M();" is the standard's example of a null port)
//   - CHK3: c3_if has end label c3_if and declares variable a
//   - CHK4: 'interface automatic c4_if' has automatic lifetime and declares function get_one
//   - CHK5: 'interface static c5_if' has static lifetime; c1_if (no keyword) is static too (default)
//   - top instantiates u1..u5, each bound to the matching interface definition
//   - No errors: the whole file is legal
// Not checked:
//   - Run-time result of get_one()
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_decl_basic
//  19  :description: basic interface declaration forms
//  20  :tags: 25.3
//  21  */
//  22
//  23  // Checks in this file:
//  24  //   CHK1: empty interface without port list
//  25  //   CHK2: interface with empty port list parentheses
//  26  //   CHK3: endinterface with a matching end label
//  27  //   CHK4: interface with automatic lifetime and a function
//  28  //   CHK5: interface with static lifetime
//  29
//  30  // CHK1
//  31  interface c1_if;
//  32  endinterface
//  33
//  34  // CHK2
//  35  interface c2_if();
//  36  endinterface
//  37
//  38  // CHK3
//  39  interface c3_if;
//  40    logic a;
//  41  endinterface : c3_if
//  42
//  43  // CHK4
//  44  interface automatic c4_if;
//  45    function int get_one();
//  46      int x = 1;
//  47      return x;
//  48    endfunction
//  49  endinterface
//  50
//  51  // CHK5
//  52  interface static c5_if;
//  53    logic a;
//  54  endinterface
//  55
//  56  module top;
//  57    c1_if u1();
//  58    c2_if u2();
//  59    c3_if u3();
//  60    c4_if u4();
//  61    c5_if u5();
//  62  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/function.h>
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

class IfDeclBasicTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3--if_decl_basic.hlc"}); }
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

  // Interface definition 'name'; an extern interface header (25.3) is skipped in favor of the declaration.
  static const hldb::Interface *getInterface(std::string_view name) {
    if (m_design->getAllInterfaces() != nullptr) {
      for (const hldb::Interface *const i : *m_design->getAllInterfaces()) {
        if ((i->getDefName() == name) && !i->getExtern()) return i;
      }
    }
    return hldb::findByDefName<hldb::Interface>(name, m_design->getAllInterfaces());
  }

  // Variable 'name' declared directly in 'scope'.
  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }
};

// CHK1/CHK2: interface c1_if; / interface c2_if(); -- neither has ports.
TEST_F(IfDeclBasicTest, InterfacesWithoutPorts) {
  const hldb::Interface *const c1 = getInterface("c1_if");
  ASSERT_NE(c1, nullptr);
  EXPECT_TRUE((c1->getPorts() == nullptr) || c1->getPorts()->empty()) << "c1_if has no port list";
  // IEEE 1800-2023 Sec 37.14 details 8, 10, 11: "M()" has one null port -- no name, no low connection.
  const hldb::Interface *const c2 = getInterface("c2_if");
  ASSERT_NE(c2, nullptr);
  ASSERT_NE(c2->getPorts(), nullptr);
  ASSERT_EQ(c2->getPorts()->size(), 1u) << "c2_if() has one null port";
  EXPECT_EQ(c2->getPorts()->at(0)->getName(), std::string_view(""));
  EXPECT_EQ(c2->getPorts()->at(0)->getLowConn(), nullptr);
}

// CHK3: endinterface : c3_if
TEST_F(IfDeclBasicTest, EndLabel) {
  const hldb::Interface *const c3 = getInterface("c3_if");
  ASSERT_NE(c3, nullptr);
  EXPECT_EQ(c3->getEndLabel(), std::string_view("c3_if"));
  EXPECT_NE(getVar(c3, "a"), nullptr) << "logic a is a variable of c3_if";
}

// CHK4/CHK5: lifetime keyword of the interface header (25.3 interface_ansi_header [ lifetime ]).
TEST_F(IfDeclBasicTest, Lifetime) {
  const hldb::Interface *const c4 = getInterface("c4_if");
  const hldb::Interface *const c5 = getInterface("c5_if");
  const hldb::Interface *const c1 = getInterface("c1_if");
  ASSERT_NE(c4, nullptr);
  ASSERT_NE(c5, nullptr);
  ASSERT_NE(c1, nullptr);
  EXPECT_TRUE(c4->getAutomatic()) << "interface automatic c4_if";
  EXPECT_FALSE(c5->getAutomatic()) << "interface static c5_if";
  EXPECT_FALSE(c1->getAutomatic()) << "the default lifetime is static";
  const hldb::Function *const f = hldb::findByName<hldb::Function>("get_one", c4->getTaskFuncs());
  ASSERT_NE(f, nullptr) << "c4_if declares function get_one";
}

TEST_F(IfDeclBasicTest, Instances) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  const std::pair<const char *, const char *> insts[] = {
      {"u1", "c1_if"}, {"u2", "c2_if"}, {"u3", "c3_if"}, {"u4", "c4_if"}, {"u5", "c5_if"}};
  for (const std::pair<const char *, const char *> &i : insts) {
    const hldb::RefInstance *const inst = getInst(top, i.first);
    ASSERT_NE(inst, nullptr) << i.first;
    EXPECT_EQ(getInstDefName(inst), std::string_view(i.second)) << i.first;
    EXPECT_NE(any_cast<hldb::InterfaceTypespec>(getInstTypespec(inst)), nullptr) << i.first << " is an interface";
  }
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfDeclBasicTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
