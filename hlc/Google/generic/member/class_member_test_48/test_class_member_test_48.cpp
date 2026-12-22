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

// Virtual interface properties of a class (IEEE 1800-2023 Sec 8.3, Sec 25.9):
//
//   class myclass;
//   virtual splinterface grinterface;         // line 7
//   virtual interface foo_if bar_if;          // line 8
//   endclass
//
// The source declares neither interface, so it shall be rejected:
// - CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
//
// Source: tests/Google/generic/member/class_member_test_48.sv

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

class ClassMemberTest48Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_48.hlc"}); }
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

TEST_F(ClassMemberTest48Test, ReportsCompUndefinedInterface) {
  // line 7: virtual splinterface grinterface;
  // line 8: virtual interface foo_if bar_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("splinterface"), 7, 9), nullptr)
      << "splinterface at line 7";
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("foo_if"), 8, 19), nullptr)
      << "foo_if at line 8";
}

TEST_F(ClassMemberTest48Test, PropertiesHaveVirtualInterfaceTypes) {
  const hldb::ClassDefn *const c = getClass("myclass");
  ASSERT_NE(c, nullptr) << "class 'myclass' not found";
  {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>("grinterface", c->getVariables());
    ASSERT_NE(v, nullptr) << "property 'grinterface' not found";
    const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(v);
    ASSERT_NE(ts, nullptr) << "grinterface shall have an interface type";
    EXPECT_TRUE(ts->getVirtual()) << "grinterface";
    EXPECT_EQ(ts->getDefName(), std::string_view("splinterface")) << "grinterface";
  }
  {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>("bar_if", c->getVariables());
    ASSERT_NE(v, nullptr) << "property 'bar_if' not found";
    const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(v);
    ASSERT_NE(ts, nullptr) << "bar_if shall have an interface type";
    EXPECT_TRUE(ts->getVirtual()) << "bar_if";
    EXPECT_EQ(ts->getDefName(), std::string_view("foo_if")) << "bar_if";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
