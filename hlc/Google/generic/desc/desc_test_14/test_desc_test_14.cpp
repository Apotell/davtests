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

// Test for tests/Google/generic/desc/desc_test_14.sv (tags: 5.6.4)
//
// Besides a metadata block comment (lines 1-6) the file holds a package
// declaration, one conditional compilation construct and a module
// declaration:
//
//    7: package foo_pkg;
//    8: endpackage
//    9: `ifdef F00
//   10: `MACRO(stuff)
//   11: `endif
//   12: module foo_mod;
//   13: endmodule
//
// IEEE 1800-2023:
//   - Sec 26.2: lines 7-8 declare the empty package foo_pkg, with no end
//     label.
//   - Sec 22.6 / Syntax 22-5: lines 9-11 are a
//     conditional_compilation_directive whose ifdef group of lines is the
//     text macro usage of line 10 (Sec 22.5.1). The tested name is F00
//     (F, zero, zero).
//   - Sec 22.6: F00 is not defined (the file has no `define and the .hlc
//     defines no macro), so line 10 is ignored: it is not expanded, and that
//     MACRO is defined nowhere does not matter. Ignored lines only have to
//     follow the lexical conventions, which line 10 does. A name tested by
//     `ifdef is neither defined nor used as a macro. Compilation resumes
//     after the `endif of line 11.
//   - Sec 23.2: lines 12-13 declare the module foo_mod with no ports, no
//     items and no end label.
//   - Sec 23.3.1: foo_mod is never instantiated, so it is the single
//     top-level module; a package is not a top-level module.
//
// Checked:
//   - no error is reported;
//   - the SourceFile records no macro definition or use, no `include and none
//     of the directives the model records as Directive objects (`timescale,
//     `default_nettype, ...);
//   - the compilation unit declares nothing;
//   - package foo_pkg is declared on lines 7-8 and module foo_mod on lines
//     12-13;
//   - no other design element is declared;
//   - foo_mod is the only top-level module.
//
// Not checked: the conditional directives themselves. Neither the SourceFile
// nor the design exposes them, so only their effect is checked.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/source_file.h>
#include <hldb/unit.h>

#include <string_view>
#include <vector>

namespace hlc {

class DescTest14Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "desc_test_14.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::SourceFile *getSourceFile() {
    return hldb::findByName<hldb::SourceFile>("desc_test_14.sv", m_design->getSourceFiles());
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

  static const hldb::Module *getFooMod() {
    return hldb::findByDefName<hldb::Module>("foo_mod", m_design->getAllModules());
  }
};

TEST_F(DescTest14Test, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Sec 22.6: F00 is only tested, and the `MACRO usage of line 10 sits in an
// ignored group of lines, so no macro is defined, used or expanded.
TEST_F(DescTest14Test, SourceFileHasNoMacrosOrOtherDirectives) {
  const hldb::SourceFile *const sourceFile = getSourceFile();
  ASSERT_NE(sourceFile, nullptr);
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroDefinitions())) << "the file defines no macro";
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroInstances()))
      << "the `MACRO usage of line 10 is ignored, not expanded";
  EXPECT_TRUE(isEmpty(sourceFile->getIncludes()));
  EXPECT_TRUE(isEmpty(sourceFile->getDirectives()));
}

// Sec 3.12.1: the package and the module are design elements, not
// compilation-unit items; the unit declares nothing.
TEST_F(DescTest14Test, CompilationUnitIsEmpty) {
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

// Sec 26.2: lines 7-8, before the conditional construct.
TEST_F(DescTest14Test, PackageFooPkgIsDeclared) {
  const hldb::Package *const package = hldb::findByDefName<hldb::Package>("foo_pkg", m_design->getAllPackages());
  ASSERT_NE(package, nullptr);
  EXPECT_EQ(package->getEndLabel(), std::string_view("")) << "'endpackage' carries no end label";
  EXPECT_EQ(package->getStartLine(), 7u);
  EXPECT_EQ(package->getEndLine(), 8u);
}

// Sec 23.2: lines 12-13, after the `endif that ends the ignored group.
TEST_F(DescTest14Test, ModuleFooModIsDeclared) {
  const hldb::Module *const module = getFooMod();
  ASSERT_NE(module, nullptr);
  EXPECT_EQ(module->getDefName(), std::string_view("foo_mod"));
  EXPECT_EQ(module->getEndLabel(), std::string_view("")) << "'endmodule' carries no end label";
  EXPECT_EQ(module->getStartLine(), 12u);
  EXPECT_EQ(module->getEndLine(), 13u);
}

TEST_F(DescTest14Test, NoOtherDesignElements) {
  EXPECT_TRUE(isEmpty(m_design->getAllInterfaces()));
  EXPECT_TRUE(isEmpty(m_design->getAllPrograms()));
  EXPECT_TRUE(isEmpty(m_design->getAllClasses()));
  EXPECT_TRUE(isEmpty(m_design->getAllUdps()));
  EXPECT_TRUE(isEmpty(m_design->getConfigs()));
}

// Sec 23.3.1: foo_mod is never instantiated, so it is the only top-level
// module; the package is not one.
TEST_F(DescTest14Test, FooModIsTheOnlyTopLevelModule) {
  const hldb::Module *const module = getFooMod();
  ASSERT_NE(module, nullptr);
  EXPECT_TRUE(isTopLevel(module));
  EXPECT_EQ(getTopLevelCount(), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
