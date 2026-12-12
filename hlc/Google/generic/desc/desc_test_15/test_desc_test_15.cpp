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

// Test for tests/Google/generic/desc/desc_test_15.sv (tags: 5.6.4)
//
// Besides comments (license lines 1-7, a metadata block comment on lines
// 10-15) the file holds one conditional compilation construct:
//
//   16: `ifdef ASIC
//   17: module module_asic;
//   18: endmodule
//   19: `else  // ASIC
//   20: module module_fpga;
//   21: endmodule
//   22: `endif  // ASIC
//
// IEEE 1800-2023:
//   - Sec 22.6 / Syntax 22-5: lines 16-22 are a
//     conditional_compilation_directive with an ifdef group (module
//     module_asic) and an else group (module module_fpga). The one-line
//     comments after `else and `endif are comments (Sec 5.4).
//   - Sec 22.6: ASIC is not defined (the file has no `define and the .hlc
//     defines no macro), so lines 17-18 are ignored and lines 20-21 are
//     compiled: module_fpga is declared, module_asic is not. A name tested
//     by `ifdef is neither defined nor used as a macro.
//   - Sec 23.2: "module module_fpga; endmodule" declares a module with no
//     ports, no items and no end label.
//   - Sec 23.3.1: module_fpga is never instantiated, so it is the single
//     top-level module.
//
// Checked:
//   - no error is reported;
//   - the SourceFile records no macro definition or use, no `include and none
//     of the directives the model records as Directive objects (`timescale,
//     `default_nettype, ...);
//   - the compilation unit declares nothing;
//   - module_fpga is declared on lines 20-21, module_asic is not;
//   - no other design element is declared;
//   - module_fpga is the only top-level module.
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

class DescTest15Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "desc_test_15.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::SourceFile *getSourceFile() {
    return hldb::findByName<hldb::SourceFile>("desc_test_15.sv", m_design->getSourceFiles());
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

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(DescTest15Test, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Sec 22.6: ASIC is only tested, never defined or used.
TEST_F(DescTest15Test, SourceFileHasNoMacrosOrOtherDirectives) {
  const hldb::SourceFile *const sourceFile = getSourceFile();
  ASSERT_NE(sourceFile, nullptr);
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroDefinitions())) << "`ifdef ASIC does not define ASIC";
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroInstances())) << "`ifdef ASIC does not use ASIC";
  EXPECT_TRUE(isEmpty(sourceFile->getIncludes()));
  EXPECT_TRUE(isEmpty(sourceFile->getDirectives()));
}

// Sec 3.12.1: the module is a design element, not a compilation-unit item;
// the unit declares nothing.
TEST_F(DescTest15Test, CompilationUnitIsEmpty) {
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

// Sec 22.6: ASIC is not defined, so the else group of lines 20-21 is compiled.
TEST_F(DescTest15Test, ModuleFpgaIsDeclared) {
  const hldb::Module *const module = getModule("module_fpga");
  ASSERT_NE(module, nullptr) << "lines 20-21 are in the processed else group of lines";
  EXPECT_EQ(module->getDefName(), std::string_view("module_fpga"));
  EXPECT_EQ(module->getEndLabel(), std::string_view("")) << "'endmodule' carries no end label";
  EXPECT_EQ(module->getStartLine(), 20u);
  EXPECT_EQ(module->getEndLine(), 21u);
}

// Sec 22.6: lines 17-18 are in the ignored ifdef group of lines.
TEST_F(DescTest15Test, ModuleAsicIsNotDeclared) { EXPECT_EQ(getModule("module_asic"), nullptr); }

TEST_F(DescTest15Test, NoOtherDesignElements) {
  EXPECT_TRUE(isEmpty(m_design->getAllInterfaces()));
  EXPECT_TRUE(isEmpty(m_design->getAllPrograms()));
  EXPECT_TRUE(isEmpty(m_design->getAllPackages()));
  EXPECT_TRUE(isEmpty(m_design->getAllClasses()));
  EXPECT_TRUE(isEmpty(m_design->getAllUdps()));
  EXPECT_TRUE(isEmpty(m_design->getConfigs()));
}

// Sec 23.3.1: module_fpga is never instantiated, so it is the only top-level
// module.
TEST_F(DescTest15Test, ModuleFpgaIsTheOnlyTopLevelModule) {
  const hldb::Module *const module = getModule("module_fpga");
  ASSERT_NE(module, nullptr);
  EXPECT_TRUE(isTopLevel(module));
  EXPECT_EQ(getTopLevelCount(), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
