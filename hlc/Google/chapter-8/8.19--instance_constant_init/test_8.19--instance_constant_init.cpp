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

// Source under test: tests/Google/chapter-8/8.19--instance_constant_init.sv
//
// IEEE 1800-2023 Sec 8.19: an instance constant (a const class property
// without an initial value) "can be assigned a value at run time, but the
// assignment can only be done once in the corresponding class constructor".
// Each constructor below assigns its constants once per run:
//   - c_branch: ic in the two branches of an if-else, jc in the items of a
//     case statement; no run executes two of them.
//   - c_elements: each element of the unpacked arrays ia and ib once, ib in
//     a foreach loop over its own elements.
//   - c_extern: ic in a constructor declared extern and defined out of block
//     (function c_extern::new, Sec 8.24), which is c_extern's constructor.
//
// Checked:
//   - Every property is a constant (vpiConstantVariable, Sec 37.17).
//   - The out-of-block constructor is a method of c_extern whose single
//     statement assigns c_extern's ic.
//   - The file is legal, so it compiles without errors.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>
#include <utility>

namespace hlc {

class InstanceConstantInitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.19--instance_constant_init.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }
};

TEST_F(InstanceConstantInitTest, PropertiesAreConstants) {
  const std::pair<std::string_view, std::string_view> properties[] = {
      {"c_branch", "ic"}, {"c_branch", "jc"}, {"c_elements", "ia"}, {"c_elements", "ib"}, {"c_extern", "ic"}};
  for (const auto &[className, propertyName] : properties) {
    const hldb::ClassDefn *const cls = getClass(className);
    ASSERT_NE(cls, nullptr) << className;
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>(propertyName, cls->getVariables());
    ASSERT_NE(var, nullptr) << className << "::" << propertyName;
    EXPECT_TRUE(var->getConstantVariable()) << className << "::" << propertyName << " is const (Sec 8.19)";
    EXPECT_EQ(var->getExpr(), nullptr) << className << "::" << propertyName << " has no initial value";
  }
}

TEST_F(InstanceConstantInitTest, OutOfBlockConstructorAssignsTheClassConstant) {
  const hldb::ClassDefn *const cls = getClass("c_extern");
  ASSERT_NE(cls, nullptr);
  const hldb::Function *const ctor = hldb::findByName<hldb::Function>("new", cls->getMethods());
  ASSERT_NE(ctor, nullptr) << "Sec 8.24: function c_extern::new is a method of c_extern";
  EXPECT_EQ(ctor->getStartLine(), 52u);

  const hldb::Any *stmt = ctor->getStmt();
  if (const hldb::Begin *const block = ctor->getStmt<hldb::Begin>()) {
    ASSERT_NE(block->getStmts(), nullptr);
    ASSERT_EQ(block->getStmts()->size(), 1u);
    stmt = block->getStmts()->front();
  }
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(stmt);
  ASSERT_NE(assignment, nullptr) << "the body is 'ic = v;'";
  EXPECT_EQ(assignment->getStartLine(), 53u);
  const hldb::RefObj *const lhs = assignment->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), hldb::findByName<hldb::Variable>("ic", cls->getVariables()));
}

TEST_F(InstanceConstantInitTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
