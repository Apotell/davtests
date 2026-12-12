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

// Test for tests/Google/generic/desc/desc_test_16.sv (tags: 5.6.4)
//
// Besides comments (license lines 1-7, a metadata block comment on lines
// 10-15) the file holds one conditional compilation construct:
//
//   16: `ifdef ASIC
//   17: module module_asic;
//   18: endmodule
//   19: `elsif FPGA  // ASIC
//   20: module module_fpga;
//   21: endmodule
//   22: `endif  // ASIC
//
// IEEE 1800-2023:
//   - Sec 22.6 / Syntax 22-5: lines 16-22 are a
//     conditional_compilation_directive with an ifdef group (module
//     module_asic) and an elsif group (module module_fpga). The one-line
//     comments after `elsif FPGA and `endif are comments (Sec 5.4).
//   - Sec 22.6: neither ASIC nor FPGA is defined (the file has
//     no `define and the .hlc defines no macro),
//     and there is no `else, so both groups of lines are ignored: neither
//     module is declared. A name tested by `ifdef or `elsif is neither
//     defined nor used as a macro.
//   - Sec 3.12.1, A.1.2: no source text remains; an empty compilation unit is
//     legal (source_text ::= [ timeunits_declaration ] { description }).
//   - Sec 23.3.1: with no module there is no top-level module.
//
// Checked:
//   - no error is reported;
//   - the SourceFile records no macro definition or use, no `include and none
//     of the directives the model records as Directive objects (`timescale,
//     `default_nettype, ...);
//   - the compilation unit declares nothing;
//   - neither module_asic nor module_fpga is declared;
//   - the design has no design element and no top-level module or program.
//
// Not checked: the conditional directives themselves. Neither the SourceFile
// nor the design exposes them, so only their effect is checked.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/source_file.h>
#include <hldb/unit.h>

#include <string_view>
#include <vector>

namespace hlc {

class DescTest16Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "desc_test_16.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::SourceFile *getSourceFile() {
    return hldb::findByName<hldb::SourceFile>("desc_test_16.sv", m_design->getSourceFiles());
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

TEST_F(DescTest16Test, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Sec 22.6: ASIC and FPGA are only tested, never defined or used.
TEST_F(DescTest16Test, SourceFileHasNoMacrosOrOtherDirectives) {
  const hldb::SourceFile *const sourceFile = getSourceFile();
  ASSERT_NE(sourceFile, nullptr);
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroDefinitions())) << "a name tested by `ifdef/`elsif is not defined";
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroInstances())) << "a name tested by `ifdef/`elsif is not a macro use";
  EXPECT_TRUE(isEmpty(sourceFile->getIncludes()));
  EXPECT_TRUE(isEmpty(sourceFile->getDirectives()));
}

// Sec 3.12.1: the file forms a compilation unit, which declares nothing.
TEST_F(DescTest16Test, CompilationUnitIsEmpty) {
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

TEST_F(DescTest16Test, DesignHasNoDesignElements) {
  EXPECT_TRUE(isEmpty(m_design->getAllModules()));
  EXPECT_TRUE(isEmpty(m_design->getAllInterfaces()));
  EXPECT_TRUE(isEmpty(m_design->getAllPrograms()));
  EXPECT_TRUE(isEmpty(m_design->getAllPackages()));
  EXPECT_TRUE(isEmpty(m_design->getAllClasses()));
  EXPECT_TRUE(isEmpty(m_design->getAllUdps()));
  EXPECT_TRUE(isEmpty(m_design->getConfigs()));
}

// Sec 23.3.1: with no module or program there is no top-level one.
TEST_F(DescTest16Test, NoTopLevel) { EXPECT_EQ(getTopLevelCount(), 0u); }

// Sec 22.6: lines 17-18 and 20-21 are in ignored groups of lines.
TEST_F(DescTest16Test, ModulesOfIgnoredGroupsAreNotDeclared) {
  EXPECT_EQ(hldb::findByDefName<hldb::Module>("module_asic", m_design->getAllModules()), nullptr);
  EXPECT_EQ(hldb::findByDefName<hldb::Module>("module_fpga", m_design->getAllModules()), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
