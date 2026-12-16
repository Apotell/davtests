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

// Test for tests/Google/chapter-22/dummy_include.sv (tags: 22.4)
//
// The file is a helper meant to be pulled in by `include. Compiled on its
// own, it holds nothing but comments (license lines 1-7, a metadata block
// comment on lines 10-15):
//
//   /*
//   :name: dummy_include
//   :description: Utility for testing `include directive
//   :type: preprocessing
//   :tags: 22.4
//   */
//
// IEEE 1800-2023:
//   - Sec 5.4: comments carry no meaning; the "`include" inside the block
//     comment is comment text, not a directive (Sec 22.1: directives are
//     recognized outside comments only).
//   - Sec 3.12.1: every file compiled is part of a compilation unit, even one
//     with no declarations; an empty compilation unit is legal
//     (source_text ::= [timeunits_declaration] { description }, A.1.2).
//   - Sec 23.3.1: top-level modules are the modules never instantiated; with
//     no module at all there is none.
//
// Checked:
//   - no error is reported;
//   - the file is recorded as one SourceFile with no `include, no macro
//     definition or use and no other compiler directive;
//   - the file belongs to a compilation unit, and that unit declares nothing;
//   - the design has no design element and no top-level module or program.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/source_file.h>
#include <hldb/unit.h>

#include <string_view>
#include <vector>

namespace hlc {

class DummyIncludeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "dummy_include.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::SourceFile *getSourceFile() {
    return hldb::findByName<hldb::SourceFile>("dummy_include.sv", m_design->getSourceFiles());
  }

  // The compilation unit holding the file under test (Sec 3.12.1).
  static const hldb::Unit *getUnit() {
    const hldb::SourceFile *const sourceFile = getSourceFile();
    if ((sourceFile == nullptr) || (m_design->getUnits() == nullptr)) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (hldb::findByName<hldb::SourceFile>(sourceFile->getName(), unit->getSourceFiles()) != nullptr) return unit;
    }
    return nullptr;
  }
};

TEST_F(DummyIncludeTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// The "`include" text sits inside a block comment (Sec 5.4, 22.1), so the file
// has no directive of any kind.
TEST_F(DummyIncludeTest, SourceFileHasNoDirectives) {
  const hldb::SourceFile *const sourceFile = getSourceFile();
  ASSERT_NE(sourceFile, nullptr);
  EXPECT_TRUE(isEmpty(sourceFile->getIncludes())) << "the `include in the comment is not a directive";
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroDefinitions()));
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroInstances()));
  EXPECT_TRUE(isEmpty(sourceFile->getDirectives()));
}

// Sec 3.12.1: the file forms a compilation unit, which declares nothing.
TEST_F(DummyIncludeTest, CompilationUnitIsEmpty) {
  const hldb::Unit *const unit = getUnit();
  ASSERT_NE(unit, nullptr) << "the file should belong to a compilation unit";
  EXPECT_TRUE(isEmpty(unit->getParameters()));
  EXPECT_TRUE(isEmpty(unit->getVariables()));
  EXPECT_TRUE(isEmpty(unit->getNets()));
  EXPECT_TRUE(isEmpty(unit->getTypedefs()));
  EXPECT_TRUE(isEmpty(unit->getTaskFuncs()));
  EXPECT_TRUE(isEmpty(unit->getClassDefns()));
  EXPECT_TRUE(isEmpty(unit->getCheckerDecls()));
  EXPECT_TRUE(isEmpty(unit->getPackageImports()));
}

TEST_F(DummyIncludeTest, DesignHasNoDesignElements) {
  EXPECT_TRUE(isEmpty(m_design->getAllModules()));
  EXPECT_TRUE(isEmpty(m_design->getAllInterfaces()));
  EXPECT_TRUE(isEmpty(m_design->getAllPrograms()));
  EXPECT_TRUE(isEmpty(m_design->getAllPackages()));
  EXPECT_TRUE(isEmpty(m_design->getAllClasses()));
  EXPECT_TRUE(isEmpty(m_design->getAllUdps()));
  EXPECT_TRUE(isEmpty(m_design->getConfigs()));
}

// Sec 23.3.1: with no module or program there is no top-level one.
TEST_F(DummyIncludeTest, NoTopLevel) { EXPECT_EQ(getTopLevelCount(), 0u); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
