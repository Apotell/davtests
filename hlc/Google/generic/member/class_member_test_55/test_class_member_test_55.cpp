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

// A static constraint block with a soft constraint (IEEE 1800-2023 Sec 8.3, Sec 18.5.10, Sec 18.5.13):
//
//   class myclass extends uvm_object;          // line 6
//   static constraint size_c {
//     soft A inside {[1:10]};
//     A + B <= C;
//   }
//   endclass
//
// The source declares no base class uvm_object, so it shall be rejected:
// - CompUndefinedBaseClass: the class named by extends shall be declared (Sec 8.13).
// The names in the constraint could be inherited from uvm_object, so they are not reported.
//
// Source: tests/Google/generic/member/class_member_test_55.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/operation.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest55Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_55.hlc"}); }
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

  static const hldb::Constraint *getConstraint(std::string_view cname, std::string_view name) {
    const hldb::ClassDefn *const c = getClass(cname);
    return (c == nullptr) ? nullptr : hldb::findByName<hldb::Constraint>(name, c->getConstraints());
  }
};

TEST_F(ClassMemberTest55Test, ReportsCompUndefinedBaseClass) {
  // line 6: class myclass extends uvm_object;
  EXPECT_NE(findEvent(EventType::CompUndefinedBaseClass, std::string_view("uvm_object"), 6, 23), nullptr)
      << "uvm_object at line 6";
}

TEST_F(ClassMemberTest55Test, StaticConstraintHasTwoItems) {
  const hldb::Constraint *const k = getConstraint("myclass", "size_c");
  ASSERT_NE(k, nullptr) << "constraint 'size_c' not found";
  EXPECT_FALSE(k->getAutomatic()) << "static constraint (Sec 37.34)";
  EXPECT_TRUE(k->getIsConstraintEnabled());
  ASSERT_NE(k->getConstraintItems(), nullptr);
  ASSERT_EQ(k->getConstraintItems()->size(), 2u);
  {
    const hldb::Operation *const in = any_cast<hldb::Operation>(k->getConstraintItems()->at(0));
    ASSERT_NE(in, nullptr) << "soft A inside {[1:10]}";
    EXPECT_EQ(in->getOpType(), vpiInsideOp);
    EXPECT_TRUE(in->getSoft()) << "soft constraint (Sec 18.5.13)";
  }
  {
    const hldb::Operation *const le = any_cast<hldb::Operation>(k->getConstraintItems()->at(1));
    ASSERT_NE(le, nullptr) << "A + B <= C";
    EXPECT_EQ(le->getOpType(), vpiLeOp);
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
