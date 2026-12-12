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

// Test for tests/Google/generic/class/class_test_60.sv (tags: 6.15 8.3)
//
// Lines 1-14 hold the license and metadata comments. The SystemVerilog text
// is:
//
//   15: class pp_class;
//   16: `ifdef DEBUGGER
//   17: `ifdef VERBOSE
//   18: `endif
//   19: `endif
//   20: endclass
//   21:
//   22: module test;
//   23: endmodule
//
// IEEE 1800-2023:
//   - Sec 22.6: conditional compilation directives may be nested. The outer
//     `ifdef tests whether DEBUGGER is defined as a text macro. It is not:
//     the file has no `define and the command line defines no macro. So the
//     outer group (lines 17-18) is not compiled; the nested `ifdef/`endif
//     pair still delimits the nesting, so the `endif on line 19 closes the
//     outer `ifdef. Both groups are empty anyway. The identifiers after
//     `ifdef are only tested, never substituted: they are no macro usage.
//   - Sec 8.3, 3.12.1: pp_class is declared in the compilation-unit scope,
//     with no class item, so it has no class property (Sec 8.2).
//   - Sec 22.12: the compiler maintains the line numbers of the source.
//   - Sec 23.3.1: module test is never instantiated, so it is a top-level
//     module.
//
// Checked:
//   - no error is reported;
//   - pp_class is a user-defined class of the compilation unit with no
//     extends clause, on lines 15-20;
//   - it has no property;
//   - the source file has no `define, no macro usage and no `include;
//   - module test is the only top-level module and declares no class.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/source_file.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <string_view>
#include <vector>

namespace hlc {

class ClassTest60Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_60.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::SourceFile *getSourceFile() {
    return hldb::findByName<hldb::SourceFile>("class_test_60.sv", m_design->getSourceFiles());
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

  static const hldb::ClassDefn *getClass() {
    const hldb::Unit *const unit = getUnit();
    return (unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("pp_class", unit->getClassDefns());
  }
};

TEST_F(ClassTest60Test, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// The `endif on line 19 closes the outer `ifdef, so endclass on line 20 ends
// the class (Sec 22.6 nesting).
TEST_F(ClassTest60Test, ClassPpClassIsInCompilationUnit) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr) << "Sec 3.12.1: pp_class is declared outside any design element";
  EXPECT_EQ(cls->getDefName(), std::string_view("pp_class"));
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: pp_class has no extends clause";
  EXPECT_EQ(cls->getStartLine(), 15u);
  EXPECT_EQ(cls->getEndLine(), 20u) << "Sec 22.12: line numbers are kept through conditional compilation";
}

// The crux of this file: the only text in the class body is the nested
// conditional block, whose groups are empty (Sec 22.6).
TEST_F(ClassTest60Test, ClassHasNoProperties) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  EXPECT_TRUE(isEmpty(cls->getVariables()));
}

// Sec 22.6: `ifdef only tests its identifier; the file defines no macro.
TEST_F(ClassTest60Test, SourceFileHasNoMacroDefinitionOrUse) {
  const hldb::SourceFile *const sourceFile = getSourceFile();
  ASSERT_NE(sourceFile, nullptr);
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroDefinitions())) << "the file has no `define";
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroInstances()))
      << "Sec 22.6: the identifiers after `ifdef are tested, not substituted";
  EXPECT_TRUE(isEmpty(sourceFile->getIncludes()));
}

TEST_F(ClassTest60Test, ModuleTestIsTopLevel) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  EXPECT_TRUE(isTopLevel(module)) << "Sec 23.3.1: test is never instantiated";
  EXPECT_EQ(getTopLevelCount(), 1u);
  EXPECT_TRUE(isEmpty(module->getClassDefns())) << "Sec 3.12.1: pp_class is declared outside test";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
