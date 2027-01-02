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

// DpiSyntaxTest (35--dpi-syntax.hlc) covers the syntax of DPI import and export declarations
// (Syntax 35-1 and 35-2), one construct per source file.
//
// Tests for the IEEE 1800-2023 Clause 35 (DPI) error scenarios catalogued in
// sv_error_catalog_Latest.xlsx / docs/error_catalog.xml (rows 1108, 1109,
// 1123).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// r1108_m compiles, and the import raises three syntax errors starting at
// 14:17. Those are NOT enforcement of 35.4 -- a control fixture importing with
// a perfectly legal escaped linkage name is rejected identically, while the
// same import written with a plain (non-escaped) identifier parses cleanly.
// HLC simply cannot parse an escaped identifier in the linkage-name position,
// legal or not, so the syntax errors are asserted nowhere below.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func_decl.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

// -------------------------------------------------------------------------------------------------
// Tests for the syntax of DPI import and export declarations (Syntax 35-1 and 35-2). Each case is
// in its own source file, so that a syntax error in one cannot hide another:
//   - 35--dpi-unnamed-formals.sv, 35--dpi-escaped-c-identifier.sv: legal forms
//   - 35--dpi-pure-task.sv, 35--dpi-no-result-type.sv, 35--dpi-export-property.sv,
//     35--dpi-export-in-class.sv: forms the grammar does not allow

class DpiSyntaxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "35--dpi-syntax.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // True when a syntax error is reported at 'line' of the source file named 'file'.
  bool hasSyntaxError(std::string_view file, uint32_t line) {
    for (const Event *event : findEvents(EventType::ParseError, line)) {
      const EventArg *const where = event->getArgument(0);
      if (where == nullptr) continue;
      const std::string_view path = where->m_file;
      if ((path.size() >= file.size()) && (path.substr(path.size() - file.size()) == file)) return true;
    }
    return false;
  }

  static const hldb::TaskFuncDecl *getDecl(std::string_view module, std::string_view name) {
    const hldb::Module *const m = hldb::findByDefName<hldb::Module>(module, m_design->getAllModules());
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::TaskFuncDecl>(name, m->getTaskFuncDecls());
  }

  // Checks that 'decl' has one unnamed input formal of type 'type'.
  static void expectOneUnnamedInput(const hldb::TaskFuncDecl *decl, hldb::AnyType type) {
    ASSERT_NE(decl, nullptr);
    ASSERT_NE(decl->getIODecls(), nullptr) << decl->getName();
    ASSERT_EQ(decl->getIODecls()->size(), 1u) << decl->getName();
    const hldb::IODecl *const io = decl->getIODecls()->at(0);
    EXPECT_EQ(io->getDirection(), vpiInput) << decl->getName();
    ASSERT_NE(io->getTypespec(), nullptr) << decl->getName();
    ASSERT_NE(io->getTypespec()->getActual(), nullptr) << decl->getName();
    EXPECT_EQ(io->getTypespec()->getActual()->getAnyType(), type) << decl->getName();
  }
};

// 35.5.4 (p.977): "Formal argument names are optional unless argument binding by name is needed."
// Syntax A.2.7 footnote 28 (p.1217): "it shall be illegal to omit the explicit port_identifier except
// within a function_prototype or task_prototype." Examples of 35.5.4 (p.978).
TEST_F(DpiSyntaxTest, ImportWithUnnamedFormals) {
  GTEST_SKIP() << "HLC reports a syntax error for a formal argument without a name in a DPI import "
                  "(IEEE 1800-2023 35.5.4)";
  expectOneUnnamedInput(getDecl("m_unnamed", "sin"), hldb::AnyType::RealTypespec);
  expectOneUnnamedInput(getDecl("m_unnamed", "newElem"), hldb::AnyType::BitTypespec);
}

// 35.4 (p.972): "Should a global name clash with a SystemVerilog keyword or a reserved name, it shall
// take the form of an escaped identifier. The leading backslash ( \ ) character and the trailing white
// space shall be stripped off by the SystemVerilog tool to create the linkage identifier." Example:
// import "DPI-C" \begin = function void \init[2] (); // "begin" is a linkage name
TEST_F(DpiSyntaxTest, EscapedKeywordAsCIdentifier) {
  GTEST_SKIP() << "HLC reports a syntax error for an escaped identifier written as the c_identifier "
                  "of a DPI import (IEEE 1800-2023 35.4)";
  const hldb::TaskFuncDecl *const decl = getDecl("m_escaped", "init[2]");
  ASSERT_NE(decl, nullptr);
  EXPECT_EQ(decl->getAccessType(), vpiDPIImportAcc);
  EXPECT_EQ(decl->getDPICIdentifier(), std::string_view("begin"));
}

// Syntax 35-1 (p.977): dpi_task_import_property ::= context. 35.5.1.3 (p.973): "An imported task can
// never be declared pure."
TEST_F(DpiSyntaxTest, PureImportedTask) { EXPECT_TRUE(hasSyntaxError("35--dpi-pure-task.sv", 24)); }

// 35.5.5 (p.979): "An imported function declaration shall explicitly specify a data type or void for
// the type of the function's return result." Syntax 35-1: function_prototype ::= function
// data_type_or_void function_identifier [ ( [ tf_port_list ] ) ]
TEST_F(DpiSyntaxTest, ImportedFunctionWithoutResultType) {
  GTEST_SKIP() << "HLC accepts an imported function declared without a result type (IEEE 1800-2023 "
                  "35.5.5)";
  EXPECT_TRUE(hasSyntaxError("35--dpi-no-result-type.sv", 24));
}

// Syntax 35-2 (p.982): export dpi_spec_string [ c_identifier = ] function function_identifier ; --
// an export declaration takes no property ("all export functions are always context functions").
TEST_F(DpiSyntaxTest, ExportWithProperty) { EXPECT_TRUE(hasSyntaxError("35--dpi-export-property.sv", 24)); }

// 35.7 (p.982): "Class member functions cannot be exported"; A.1.9: a class_item cannot be a
// dpi_import_export.
TEST_F(DpiSyntaxTest, ExportInsideClass) { EXPECT_TRUE(hasSyntaxError("35--dpi-export-in-class.sv", 25)); }

class Chapter35ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "35--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // IEEE 1800-2023 35.5.4: dpi_spec_string ::= "DPI-C" | "DPI". Both forms are
  // recorded on the imported subroutine (vpiDPICStr, sv_vpi_user.h); the
  // quoted string is never a Constant of its own.
  static void expectDpiImport(std::string_view moduleName, std::string_view funcName, int32_t dpiStr) {
    const hldb::Module *const module = hldb::findByDefName<hldb::Module>(moduleName, m_design->getAllModules());
    ASSERT_NE(module, nullptr) << moduleName;
    ASSERT_NE(module->getTaskFuncDecls(), nullptr) << moduleName;
    ASSERT_EQ(module->getTaskFuncDecls()->size(), 1u) << moduleName;
    const hldb::TaskFuncDecl *const decl = module->getTaskFuncDecls()->at(0);
    ASSERT_NE(decl, nullptr) << moduleName;
    EXPECT_EQ(decl->getName(), funcName);
    EXPECT_EQ(decl->getAccessType(), vpiDPIImportAcc) << funcName;
    EXPECT_EQ(decl->getDPICStr(), dpiStr) << funcName;
  }
};

// --- row 1108: linkage names follow C identifier rules (35.4) ---------------

TEST_F(Chapter35ErrorRulesTest, Row1108_LinkageNameThatIsNotACIdentifierIsRejected) {
  // catalog row 1108 | 35.4 | COMP
  // "A global name shall follow C conventions for naming: the name shall start
  // with a letter or underscore, followed by letters, digits or underscores."
  // When the name is written as an escaped identifier the leading backslash
  // and trailing whitespace are stripped first, and the result shall still
  // comply. The import on line 14 strips to "init[1]", which does not.
  //
  // The escaped form is what makes this rule reachable at all -- the brackets
  // could not appear in a plain identifier -- and it is also what HLC cannot
  // parse today, so this row is blocked behind a grammar gap rather than
  // merely unchecked.
  GTEST_SKIP() << "HLC cannot parse an escaped identifier as a DPI linkage name at all -- a legal "
                  "escaped name is rejected the same way -- so the syntax errors on this line are a "
                  "grammar gap, not this rule. IEEE 1800-2023 35.4 requires the stripped linkage "
                  "name to be a valid C identifier";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "init[1]", 14, 18), nullptr)
      << "a DPI linkage name must be a valid C identifier (IEEE 1800-2023 35.4)";
}

// --- row 1109: same c_identifier must use the same DPI version string (35.4)

TEST_F(Chapter35ErrorRulesTest, Row1109_SameCIdentifierMustUseSameDpiVersionString) {
  // catalog row 1109 | 35.4 | LINT
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 35.4)";
  // All declarations using the same c_identifier shall be declared with the
  // same DPI version string; r1109_m uses "DPI-C" and r1109_n uses "DPI"
  // for the same c_identifier 'r1109_f'.
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "r1109_n"), nullptr)
      << "mixing the deprecated 'DPI' and 'DPI-C' spec strings for one c_identifier is illegal (IEEE 1800-2023 35.4)";
}

// --- row 1123: the deprecated "DPI" spec string must be diagnosed (35.5.4) --

TEST_F(Chapter35ErrorRulesTest, Row1123_DeprecatedDpiSpecStringIsDiagnosed) {
  // catalog row 1123 | 35.5.4 | COMP
  // Use of the deprecated dpi_spec_string "DPI" shall generate a
  // compile-time warning or error stating that "DPI" is deprecated and
  // should be replaced with "DPI-C".
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "r1123_f"), nullptr)
      << "the deprecated 'DPI' spec string must be diagnosed (IEEE 1800-2023 35.5.4)";
}

// IEEE 1800-2023 35.5.4 (p.978): "Use of the string "DPI" shall generate a compile-time warning or
// error." The rule applies to every use of the string, independent of any other declaration of the
// c_identifier, so the `import "DPI"` of r1109_f in r1109_n (line 25) is diagnosed on its own, as
// the one in r1123_m is. (The mixed "DPI"/"DPI-C" rule of row 1109 is a separate requirement.)
TEST_F(Chapter35ErrorRulesTest, DeprecatedDpiSpecStringOfRow1109ImportIsDiagnosed) {
  ASSERT_NE(findEvent(EventType::IllegalDpiDeclaration, "r1109_f", 25, 3), nullptr)
      << "35.5.4: the deprecated 'DPI' spec string on the r1109_f import must be diagnosed";
}

// --- the dpi_spec_string is a property of the import, not an expression ------

TEST_F(Chapter35ErrorRulesTest, DpiCSpecStringIsRecordedOnTheImport) { expectDpiImport("r1109_m", "r1109_f", vpiDPIC); }

TEST_F(Chapter35ErrorRulesTest, DeprecatedDpiSpecStringIsRecordedOnTheImport) {
  expectDpiImport("r1109_n", "r1109_f", vpiDPI);
  expectDpiImport("r1123_m", "r1123_f", vpiDPI);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
