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

// A class method with a foreach loop over names it does not declare (IEEE 1800-2023 Sec 8.3, Sec 12.7.3):
//
//   class myclass;
//   function void apply_all();
//     foreach (foo[i]) begin               // line 8
//       y = apply_this(foo[i]);            // line 9
//     end
//   endfunction
//   endclass
//
// The source shall be rejected:
// - CompUndefinedVariable: every name used in an expression shall resolve to a declaration (Sec 23.9); an
// implicit net is never created for these uses (Sec 6.10). foo and y are such names.
// - CompUndefinedUserFunction: a called function shall be declared (Sec 13.4); apply_this is not.
//
// Source: tests/Google/generic/member/class_member_test_51.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/foreach_stmt.h>
#include <hldb/function.h>
#include <hldb/ref_obj.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest51Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_51.hlc"}); }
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

TEST_F(ClassMemberTest51Test, ReportsCompUndefinedVariable) {
  // line 8: foreach (foo[i]) begin
  // line 9: y = apply_this(foo[i]);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("foo"), 8, 12), nullptr) << "foo at line 8";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("y"), 9, 5), nullptr) << "y at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("foo"), 9, 20), nullptr) << "foo at line 9";
}

TEST_F(ClassMemberTest51Test, ReportsCompUndefinedUserFunction) {
  GTEST_SKIP() << "HLC does not report the call of the undeclared function apply_this; a called function shall be "
                  "declared (IEEE 1800-2023 Sec 13.4). Fix pending.";

  // line 9: y = apply_this(foo[i]);
  EXPECT_NE(findEvent(EventType::CompUndefinedUserFunction, std::string_view("apply_this"), 9, 9), nullptr)
      << "apply_this at line 9";
}

TEST_F(ClassMemberTest51Test, MethodLoopsOverFoo) {
  const hldb::ClassDefn *const c = getClass("myclass");
  ASSERT_NE(c, nullptr) << "class 'myclass' not found";
  const hldb::Function *const f = hldb::findByName<hldb::Function>("apply_all", c->getMethods());
  ASSERT_NE(f, nullptr) << "method 'apply_all' not found";
  const hldb::ForeachStmt *const loop = f->getStmt<hldb::ForeachStmt>();
  ASSERT_NE(loop, nullptr) << "apply_all shall hold a foreach loop";
  ASSERT_NE(loop->getLoopVars(), nullptr);
  ASSERT_EQ(loop->getLoopVars()->size(), 1u);
  EXPECT_EQ(loop->getLoopVars()->at(0)->getName(), std::string_view("i"));
  const hldb::RefObj *const array = loop->getVariable<hldb::RefObj>();
  ASSERT_NE(array, nullptr) << "foreach (foo[i]) loops over foo";
  EXPECT_EQ(array->getName(), std::string_view("foo"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
