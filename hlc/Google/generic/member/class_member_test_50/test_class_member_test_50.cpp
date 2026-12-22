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

// Virtual interface properties with a modport and parameter overrides (IEEE 1800-2023 Sec 8.3, Sec 25.9):
//
//   class myclass;
//   virtual hinterface.some_mod_port winterface;                // line 7
//   virtual interface foo_if #(J,K) bar_if, baz_if;             // line 8
//   virtual disinterface#(.N(N)).some_mod_port blinterface;     // line 9
//   endclass
//
// The source shall be rejected:
// - CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// - CompUndefinedVariable: every name used in an expression shall resolve to a declaration (Sec 23.9); an
// implicit net is never created for these uses (Sec 6.10). J, K and the value N of the override .N(N) are such names.
//
// Source: tests/Google/generic/member/class_member_test_50.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/interface_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest50Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_50.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The class 'name' declared in a compilation unit of the design, or nullptr.
  static const hldb::ClassDefn *getClass(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>(name, unit->getClassDefns())) return c;
    }
    return nullptr;
  }
};

TEST_F(ClassMemberTest50Test, ReportsCompUndefinedInterface) {
  // line 7: virtual hinterface.some_mod_port winterface;
  // line 8: virtual interface foo_if #(J,K) bar_if, baz_if;
  // line 9: virtual disinterface#(.N(N)).some_mod_port blinterface;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("hinterface"), 7, 9), nullptr)
      << "hinterface at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("foo_if"), 8, 19), nullptr)
      << "foo_if at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("disinterface"), 9, 9), nullptr)
      << "disinterface at line 9";
}

TEST_F(ClassMemberTest50Test, ReportsCompUndefinedVariable) {
  // line 8: virtual interface foo_if #(J,K) bar_if, baz_if;
  // line 9: virtual disinterface#(.N(N)).some_mod_port blinterface;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("J"), 8, 28), nullptr) << "J at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("K"), 8, 30), nullptr) << "K at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 9, 26), nullptr) << "N at line 9";
}

TEST_F(ClassMemberTest50Test, PropertiesHaveVirtualInterfaceTypes) {
  const hldb::ClassDefn *const c = getClass("myclass");
  ASSERT_NE(c, nullptr) << "class 'myclass' not found";
  {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>("winterface", c->getVariables());
    ASSERT_NE(v, nullptr) << "property 'winterface' not found";
    const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(v);
    ASSERT_NE(ts, nullptr) << "winterface shall have an interface type";
    EXPECT_TRUE(ts->getVirtual()) << "winterface";
    EXPECT_EQ(ts->getDefName(), std::string_view("hinterface")) << "winterface";
  }
  {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>("bar_if", c->getVariables());
    ASSERT_NE(v, nullptr) << "property 'bar_if' not found";
    const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(v);
    ASSERT_NE(ts, nullptr) << "bar_if shall have an interface type";
    EXPECT_TRUE(ts->getVirtual()) << "bar_if";
    EXPECT_EQ(ts->getDefName(), std::string_view("foo_if")) << "bar_if";
  }
  {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>("baz_if", c->getVariables());
    ASSERT_NE(v, nullptr) << "property 'baz_if' not found";
    const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(v);
    ASSERT_NE(ts, nullptr) << "baz_if shall have an interface type";
    EXPECT_TRUE(ts->getVirtual()) << "baz_if";
    EXPECT_EQ(ts->getDefName(), std::string_view("foo_if")) << "baz_if";
  }
  {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>("blinterface", c->getVariables());
    ASSERT_NE(v, nullptr) << "property 'blinterface' not found";
    const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(v);
    ASSERT_NE(ts, nullptr) << "blinterface shall have an interface type";
    EXPECT_TRUE(ts->getVirtual()) << "blinterface";
    EXPECT_EQ(ts->getDefName(), std::string_view("disinterface")) << "blinterface";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
