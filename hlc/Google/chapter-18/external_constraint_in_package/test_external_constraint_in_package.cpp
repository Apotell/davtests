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
// IEEE 1800-2023 Sec 23.2.2.3: a later ANSI port written with a data type but no direction inherits
// IEEE 1800-2023 Sec 18.5.1: "An external constraint block shall appear in the same scope as the
// corresponding class declaration and shall appear after the class declaration in that scope." Here
// the scope is package pk (body on line 23), which is legal. Sec 37.34 details 3-4: the class has one
// constraint c, marked extern, holding the body's item x > 0.
// Arguments: external_constraint_in_package.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constraint.h>
#include <hldb/design.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class ExternalConstraintInPackageTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "external_constraint_in_package.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ExternalConstraintInPackageTest, BodyMergedIntoPrototype) {
  const hldb::Package *const pk = hldb::findByName<hldb::Package>("pk", m_design->getAllPackages());
  ASSERT_NE(pk, nullptr);
  const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>("C", pk->getClassDefns());
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getConstraints(), nullptr);
  ASSERT_EQ(c->getConstraints()->size(), 1u);
  const hldb::Constraint *const cons = c->getConstraints()->front();
  EXPECT_EQ(cons->getName(), std::string_view("c"));
  EXPECT_EQ(cons->getAccessType(), vpiExternAcc);
  // Declared as "extern constraint c;": an explicit prototype, completed by the external block.
  EXPECT_TRUE(cons->getPrototype());
  EXPECT_TRUE(cons->getExtern());
  ASSERT_NE(cons->getConstraintItems(), nullptr);
  ASSERT_EQ(cons->getConstraintItems()->size(), 1u);
  const hldb::Operation *const item = any_cast<hldb::Operation>(cons->getConstraintItems()->front());
  ASSERT_NE(item, nullptr);
  EXPECT_EQ(item->getOpType(), vpiGtOp);
}

TEST_F(ExternalConstraintInPackageTest, CompilesWithoutErrors) {
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}