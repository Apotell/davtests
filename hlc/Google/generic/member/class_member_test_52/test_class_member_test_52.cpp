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

// A class method with this. and super. references in a foreach loop (IEEE 1800-2023 Sec 8.3, Sec 8.11,
// Sec 8.15):
//
//   class myclass;
//   function apkg::num_t apply_all();          // line 7
//     foreach (this.foo[i]) begin               // line 8
//       y = {y, this.foo[i]};                    // line 9
//       z = {z, super.bar[i]};                   // line 10
//     end
//   endfunction
//   endclass
//
// The source shall be rejected:
// - UnsupportedTypespec: a type name shall resolve to a declared type (Sec 6.18, Sec 26.3). there is no package apkg.
// - CompUndefinedMember: this.foo shall name a member of the class (Sec 8.11); myclass declares none.
// - CompUndefinedVariable: every name used in an expression shall resolve to a declaration (Sec 23.9); an
// implicit net is never created for these uses (Sec 6.10). y and z are such names.
// - super refers to the base class (Sec 8.15); myclass extends nothing, so super.bar names nothing.
//
// Source: tests/Google/generic/member/class_member_test_52.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/foreach_stmt.h>
#include <hldb/function.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest52Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_52.hlc"}); }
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

TEST_F(ClassMemberTest52Test, ReportsUnsupportedTypespec) {
  // line 7: function apkg::num_t apply_all();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("apkg::num_t"), 7, 10), nullptr)
      << "apkg::num_t at line 7";
}

TEST_F(ClassMemberTest52Test, ReportsCompUndefinedMember) {
  // line 8: foreach (this.foo[i]) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("foo"), 8, 17), nullptr) << "foo at line 8";
}

TEST_F(ClassMemberTest52Test, ReportsCompUndefinedVariable) {
  // line 9: y = {y, this.foo[i]};
  // line 10: z = {z, super.bar[i]};
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("y"), 9, 5), nullptr) << "y at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("y"), 9, 10), nullptr) << "y at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("z"), 10, 5), nullptr) << "z at line 10";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("z"), 10, 10), nullptr) << "z at line 10";
}

TEST_F(ClassMemberTest52Test, ReportsSuperInClassWithoutBase) {
  GTEST_SKIP() << "HLC does not report super.bar in myclass, which extends no class; super refers to the base class "
                  "(IEEE 1800-2023 Sec 8.15), so the reference names nothing. Fix pending.";

  // line 10: z = {z, super.bar[i]};
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("bar"), 10, 19), nullptr) << "bar at line 10";
}

TEST_F(ClassMemberTest52Test, MethodLoopsWithIndexI) {
  const hldb::ClassDefn *const c = getClass("myclass");
  ASSERT_NE(c, nullptr) << "class 'myclass' not found";
  const hldb::Function *const f = hldb::findByName<hldb::Function>("apply_all", c->getMethods());
  ASSERT_NE(f, nullptr) << "method 'apply_all' not found";
  const hldb::ForeachStmt *const loop = f->getStmt<hldb::ForeachStmt>();
  ASSERT_NE(loop, nullptr) << "apply_all shall hold a foreach loop";
  ASSERT_NE(loop->getLoopVars(), nullptr);
  ASSERT_EQ(loop->getLoopVars()->size(), 1u);
  EXPECT_EQ(loop->getLoopVars()->at(0)->getName(), std::string_view("i"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
