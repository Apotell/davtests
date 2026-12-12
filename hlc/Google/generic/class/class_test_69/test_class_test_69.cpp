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

// Test for tests/Google/generic/class/class_test_69.sv (tags: 6.15 8.3)
//
// Lines 1-14 hold the license and metadata comments. The SystemVerilog text
// is:
//
//   15: class pp_class;
//   16:   int num_packets;
//   17: `ifdef DEBUGGER
//   18: `elsif BORED
//   19: `else
//   20:   string source_name;
//   21:   string dest_name;
//   22: `endif
//   23:   int router_size;
//   24: endclass
//   25:
//   26: module test;
//   27: endmodule
//
// IEEE 1800-2023:
//   - Sec 22.6: `ifdef tests whether DEBUGGER is defined as a text macro;
//     since it is not, `elsif tests BORED. Neither is defined: the file has
//     no `define and the command line defines no macro. So the `else group
//     (lines 20-21) is compiled. The identifiers after `ifdef and `elsif are
//     only tested, never substituted: they are no macro usage.
//   - Sec 22.12: the compiler maintains the line numbers of the source, so
//     the directive lines do not shift the declarations that remain.
//   - Sec 8.3, 3.12.1: pp_class is declared in the compilation-unit scope.
//     Its class properties (Sec 8.2) are num_packets and router_size, both
//     int (Sec 6.11), and source_name and dest_name, both string (Sec 6.16);
//     all are public since none is qualified (Sec 8.18).
//   - Sec 23.3.1: module test is never instantiated, so it is a top-level
//     module.
//
// Checked:
//   - no error is reported;
//   - pp_class is a user-defined class of the compilation unit with no
//     extends clause, on lines 15-24;
//   - its properties are exactly num_packets, source_name, dest_name and
//     router_size, each public, of its declared type, on the line it is
//     written on;
//   - the source file has no `define, no macro usage and no `include;
//   - module test is the only top-level module and declares no class.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/source_file.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

class ClassTest69Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_69.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  template <typename T>
  static bool isEmpty(const hldb::CollectionT<T> *collection) {
    return (collection == nullptr) || collection->empty();
  }

  static const hldb::SourceFile *getSourceFile() {
    return hldb::findByName<hldb::SourceFile>("class_test_69.sv", m_design->getSourceFiles());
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

  static const hldb::Variable *getProperty(std::string_view name) {
    const hldb::ClassDefn *const cls = getClass();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, cls->getVariables());
  }

  // The property 'name' has the type 'type', no qualifier and is declared on
  // 'line'.
  static void expectProperty(std::string_view name, hldb::AnyType type, uint32_t line) {
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr) << "'" << name << "' should be a property of pp_class";
    ASSERT_NE(property->getTypespec(), nullptr);
    ASSERT_NE(property->getTypespec()->getActual(), nullptr);
    EXPECT_EQ(property->getTypespec()->getActual()->getAnyType(), type);
    EXPECT_EQ(property->getVisibility(), vpiPublicVis) << "Sec 8.18: no local or protected qualifier";
    EXPECT_EQ(property->getStartLine(), line) << "Sec 22.12: line numbers are kept through conditional compilation";
  }
};

TEST_F(ClassTest69Test, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ClassTest69Test, ClassPpClassIsInCompilationUnit) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr) << "Sec 3.12.1: pp_class is declared outside any design element";
  EXPECT_EQ(cls->getDefName(), std::string_view("pp_class"));
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: pp_class has no extends clause";
  EXPECT_EQ(cls->getStartLine(), 15u);
  EXPECT_EQ(cls->getEndLine(), 24u) << "Sec 22.12: line numbers are kept through conditional compilation";
}

// The crux of this file: Sec 22.6 compiles the `else group, neither DEBUGGER
// nor BORED being defined.
TEST_F(ClassTest69Test, ClassHasUnconditionalAndElseProperties) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 4u);
  EXPECT_NE(getProperty("num_packets"), nullptr);
  EXPECT_NE(getProperty("source_name"), nullptr) << "Sec 22.6: the `else group (line 20) is compiled";
  EXPECT_NE(getProperty("dest_name"), nullptr) << "Sec 22.6: the `else group (line 21) is compiled";
  EXPECT_NE(getProperty("router_size"), nullptr);
}

// Line 16: int num_packets;
TEST_F(ClassTest69Test, PropertyNumPacketsIsInt) { expectProperty("num_packets", hldb::AnyType::IntTypespec, 16u); }

// Line 20: string source_name;
TEST_F(ClassTest69Test, PropertySourceNameIsString) {
  expectProperty("source_name", hldb::AnyType::StringTypespec, 20u);
}

// Line 21: string dest_name;
TEST_F(ClassTest69Test, PropertyDestNameIsString) { expectProperty("dest_name", hldb::AnyType::StringTypespec, 21u); }

// Line 23: int router_size;
TEST_F(ClassTest69Test, PropertyRouterSizeIsInt) { expectProperty("router_size", hldb::AnyType::IntTypespec, 23u); }

// Sec 22.6: `ifdef and `elsif only test their identifiers; the file defines no
// macro.
TEST_F(ClassTest69Test, SourceFileHasNoMacroDefinitionOrUse) {
  const hldb::SourceFile *const sourceFile = getSourceFile();
  ASSERT_NE(sourceFile, nullptr);
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroDefinitions())) << "the file has no `define";
  EXPECT_TRUE(isEmpty(sourceFile->getPreprocMacroInstances()))
      << "Sec 22.6: the identifiers after `ifdef and `elsif are tested, not substituted";
  EXPECT_TRUE(isEmpty(sourceFile->getIncludes()));
}

TEST_F(ClassTest69Test, ModuleTestIsTopLevel) {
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
