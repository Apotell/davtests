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

// solve ... before constraints (IEEE 1800-2023 Sec 8.3, Sec 18.5.9):
//
//   class myclass extends uvm_object;                     // line 6
//   constraint solve_this {
//     solve x before y;
//     solve x.z before y.x;
//     solve x.z, f, g before q, r, y.x;
//     solve x.z[2], f[1], g before q, r[4], y[3].x;
//   }
//   endclass
//
// The source declares no base class uvm_object, so it shall be rejected:
// - CompUndefinedBaseClass: the class named by extends shall be declared (Sec 8.13).
// The names in the constraint could be inherited from uvm_object, so they are not reported.
//
// Source: tests/Google/generic/member/class_member_test_58.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constraint.h>
#include <hldb/constraint_ordering.h>
#include <hldb/design.h>
#include <hldb/operation.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest58Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_58.hlc"}); }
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

TEST_F(ClassMemberTest58Test, ReportsCompUndefinedBaseClass) {
  // line 6: class myclass extends uvm_object;
  EXPECT_NE(findEvent(EventType::CompUndefinedBaseClass, std::string_view("uvm_object"), 6, 23), nullptr)
      << "uvm_object at line 6";
}

TEST_F(ClassMemberTest58Test, ConstraintHasFourOrderings) {
  const hldb::Constraint *const k = getConstraint("myclass", "solve_this");
  ASSERT_NE(k, nullptr) << "constraint 'solve_this' not found";
  EXPECT_TRUE(k->getAutomatic()) << "a constraint without static (Sec 37.34)";
  EXPECT_TRUE(k->getIsConstraintEnabled());
  ASSERT_NE(k->getConstraintItems(), nullptr);
  ASSERT_EQ(k->getConstraintItems()->size(), 4u);

  const size_t befores[] = {1u, 1u, 3u, 3u};
  const size_t afters[] = {1u, 1u, 3u, 3u};
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::ConstraintOrdering *const order = any_cast<hldb::ConstraintOrdering>(k->getConstraintItems()->at(i));
    ASSERT_NE(order, nullptr) << "item " << i << " shall be solve ... before";
    ASSERT_NE(order->getSolveBefores(), nullptr) << "item " << i;
    ASSERT_NE(order->getSolveAfters(), nullptr) << "item " << i;
    EXPECT_EQ(order->getSolveBefores()->size(), befores[i]) << "item " << i;
    EXPECT_EQ(order->getSolveAfters()->size(), afters[i]) << "item " << i;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
