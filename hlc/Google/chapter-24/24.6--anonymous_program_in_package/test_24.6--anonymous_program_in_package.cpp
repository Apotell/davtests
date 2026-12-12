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

// IEEE 1800-2023 Sec 24.6: an anonymous program (program; ... endprogram) may appear in a package.
// "Items declared in an anonymous program share the same name space as the package or
// compilation-unit scope in which they are declared." So function add (line 25) and class item
// (line 28) belong to package pkg, as if declared there, and are marked as coming from an anonymous
// program (HLDB vpiAnonymousProgram).
// Source: tests/Google/chapter-24/24.6--anonymous_program_in_package.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/package.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class AnonymousProgramInPackageTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_in_package.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg() {
    return hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
  }
};

TEST_F(AnonymousProgramInPackageTest, FunctionBelongsToPackage) {
  const hldb::Package *const pkg = getPkg();
  ASSERT_NE(pkg, nullptr) << "package pkg not found";
  const hldb::Function *const add = hldb::findByName<hldb::Function>("add", pkg->getTaskFuncs());
  ASSERT_NE(add, nullptr) << "24.6: function add is in the name space of package pkg";
  EXPECT_EQ(add->getParent(), pkg);
  EXPECT_EQ(add->getStartLine(), 25u);
  EXPECT_TRUE(add->getAnonymousProgram()) << "24.6: add is declared in an anonymous program";
  ASSERT_NE(add->getIODecls(), nullptr);
  EXPECT_EQ(add->getIODecls()->size(), 2u) << "add(int a, int b)";
}

TEST_F(AnonymousProgramInPackageTest, ClassBelongsToPackage) {
  const hldb::Package *const pkg = getPkg();
  ASSERT_NE(pkg, nullptr) << "package pkg not found";
  const hldb::ClassDefn *const item = hldb::findByDefName<hldb::ClassDefn>("item", pkg->getClassDefns());
  ASSERT_NE(item, nullptr) << "24.6: class item is in the name space of package pkg";
  EXPECT_EQ(item->getParent(), pkg);
  EXPECT_EQ(item->getStartLine(), 28u);
  EXPECT_TRUE(item->getAnonymousProgram()) << "24.6: item is declared in an anonymous program";
  EXPECT_NE(hldb::findByName<hldb::Variable>("id", item->getVariables()), nullptr) << "property id of item";
}

TEST_F(AnonymousProgramInPackageTest, NoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
