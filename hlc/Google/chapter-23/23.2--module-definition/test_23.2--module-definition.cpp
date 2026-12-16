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

// Test for tests/Google/chapter-23/23.2--module-definition.sv (tags: 23.2)
//
//   15: module top();
//   16:
//   17: endmodule
//
// IEEE 1800-2023:
//   - Sec 23.2 / Syntax 23-1: a module_declaration "module top(); endmodule"
//     defines the module top with no module items; no end label is written
//     after endmodule.
//   - Sec 3.12.1: the module is written in the compilation unit of its file.
//   - Sec 22.8: without `default_nettype the default net type is wire.
//   - Sec 23.3.1: top is never instantiated, so it is the single top-level
//     module of the design.
//
// Checked:
//   - no error is reported;
//   - the module top exists, has no end label and the wire default net type;
//   - it belongs to the compilation unit of 23.2--module-definition.sv;
//   - it holds no item: no process, net, variable, instance or continuous
//     assignment;
//   - it is the only top-level module.
//
// Not checked: the port list. Whether "()" is an empty list of ports or one
// empty port (Syntax 23-2 allows "port ::= [ port_expression ]") is not
// settled by the text, and no port is referred to anywhere.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/source_file.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class ModuleDefinitionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23.2--module-definition.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(ModuleDefinitionTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ModuleDefinitionTest, ModuleTopIsDefined) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getDefName(), std::string_view("top"));
  EXPECT_EQ(top->getEndLabel(), std::string_view("")) << "'endmodule' carries no ': top' label";
  EXPECT_EQ(top->getStartLine(), 15u);
  EXPECT_EQ(top->getEndLine(), 17u);
}

// Sec 22.8: no `default_nettype directive, so the default net type is wire.
TEST_F(ModuleDefinitionTest, DefaultNetTypeIsWire) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getDefNetType(), vpiWire);
}

// Sec 3.12.1: the module is written in the compilation unit of its file.
TEST_F(ModuleDefinitionTest, ModuleBelongsToCompilationUnitOfItsFile) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Unit *const unit = hldb::getCompilationUnit(top);
  ASSERT_NE(unit, nullptr);
  EXPECT_NE(hldb::findByName<hldb::SourceFile>("23.2--module-definition.sv", unit->getSourceFiles()), nullptr);
}

TEST_F(ModuleDefinitionTest, ModuleHasNoItems) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(isEmpty(top->getProcesses()));
  EXPECT_TRUE(isEmpty(top->getNets()));
  EXPECT_TRUE(isEmpty(top->getVariables()));
  EXPECT_TRUE(isEmpty(top->getParameters()));
  EXPECT_TRUE(isEmpty(top->getRefInstances()));
  EXPECT_TRUE(isEmpty(top->getContAssigns()));
  EXPECT_TRUE(isEmpty(top->getTaskFuncs()));
}

// Sec 23.3.1: top is never instantiated, so it is the only top-level module.
TEST_F(ModuleDefinitionTest, TopIsTheOnlyTopLevelModule) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(isTopLevel(top));
  EXPECT_EQ(getTopLevelCount(), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
