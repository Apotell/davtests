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

// A constraint block with dist and if constraints (IEEE 1800-2023 Sec 8.3, Sec 18.5.3, Sec 18.5.7):
//
//   class foo_class extends bar;                          // line 6
//   constraint gain_constraint {
//     A dist {1 := 90, 0 := 10 };
//     if (c_g[A:B] == 0) c_g[K:0] == 0;
//     if (c_g[A:B] == 1) { c_g[K:0] == 1; }
//     c_g[A:B] != '1;
//   }
//   endclass
//
// The source declares no base class bar, so it shall be rejected:
// - CompUndefinedBaseClass: the class named by extends shall be declared (Sec 8.13).
// The names in the constraint could be inherited from bar, so they are not reported.
//
// Source: tests/Google/generic/member/class_member_test_57.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constr_if.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/distribution.h>
#include <hldb/operation.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest57Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_57.hlc"}); }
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

TEST_F(ClassMemberTest57Test, ReportsCompUndefinedBaseClass) {
  // line 6: class foo_class extends bar;
  EXPECT_NE(findEvent(EventType::CompUndefinedBaseClass, std::string_view("bar"), 6, 25), nullptr) << "bar at line 6";
}

TEST_F(ClassMemberTest57Test, ConstraintHasDistTwoIfsAndRelation) {
  const hldb::Constraint *const k = getConstraint("foo_class", "gain_constraint");
  ASSERT_NE(k, nullptr) << "constraint 'gain_constraint' not found";
  EXPECT_TRUE(k->getAutomatic()) << "a constraint without static (Sec 37.34)";
  EXPECT_TRUE(k->getIsConstraintEnabled());
  ASSERT_NE(k->getConstraintItems(), nullptr);
  ASSERT_EQ(k->getConstraintItems()->size(), 4u);

  const hldb::Distribution *const dist = any_cast<hldb::Distribution>(k->getConstraintItems()->at(0));
  ASSERT_NE(dist, nullptr) << "A dist {1 := 90, 0 := 10 }";
  ASSERT_NE(dist->getDistItems(), nullptr);
  EXPECT_EQ(dist->getDistItems()->size(), 2u);
  for (size_t i = 1; i < 3u; ++i) {
    const hldb::ConstrIf *const cif = any_cast<hldb::ConstrIf>(k->getConstraintItems()->at(i));
    ASSERT_NE(cif, nullptr) << "item " << i << " shall be an if constraint";
    ASSERT_NE(cif->getConstraintExprs(), nullptr) << "item " << i;
    EXPECT_EQ(cif->getConstraintExprs()->size(), 1u) << "item " << i;
  }
  const hldb::Operation *const ne = any_cast<hldb::Operation>(k->getConstraintItems()->at(3));
  ASSERT_NE(ne, nullptr) << "c_g[A:B] != '1";
  EXPECT_EQ(ne->getOpType(), vpiNeqOp);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
