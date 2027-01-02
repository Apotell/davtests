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
//
// DpiDeclarationsIllegalTest (35--dpi-declarations-illegal.hlc) covers the DPI import and export
// declarations the standard forbids, each reported on its own line. Its
// DefaultLinkageNameThatIsNotACIdentifier case is not the same as row 1108: row 1108 writes an
// explicit c_identifier as an escaped name, while that case has no c_identifier and takes the
// linkage name from an escaped subroutine name (35.5.4: "either directly or indirectly").

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func_decl.h>

namespace hlc {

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

// -------------------------------------------------------------------------------------------------
// Tests for 35--dpi-declarations-illegal.sv: DPI import and export declarations that the standard
// forbids, each reported on its own line. All of them are decided by the declarations alone.
//
// NOT CHECKED: rules that depend on the foreign-language side or on run time (35.5.1, 35.5.3,
// 35.9), and the deprecated "DPI" string, which has its own test.

class DpiDeclarationsIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "35--dpi-declarations-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// 35.5.2 (p.974): "Only nonvoid functions with no output or inout arguments can be specified as
// pure."
TEST_F(DpiDeclarationsIllegalTest, PureOnVoidOrOutputOrInoutFunction) {
  GTEST_SKIP() << "HLC accepts pure on a void import and on an import with an output or inout "
                  "argument (IEEE 1800-2023 35.5.2)";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "pv", 28), nullptr) << "void pure function";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "po", 29), nullptr) << "output argument";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "pio", 30), nullptr) << "inout argument";
}

// 35.5.5 (p.979): "The following SystemVerilog data types are allowed for imported function results:
// void, byte, shortint, int, longint, real, shortreal, chandle, and string; Scalar values of type bit
// and logic". integer is allowed for arguments (35.5.6) but not for results.
TEST_F(DpiDeclarationsIllegalTest, IntegerResultOfImport) {
  GTEST_SKIP() << "HLC accepts an import whose result type is integer (IEEE 1800-2023 35.5.5)";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "ri", 34), nullptr);
}

// 35.5.4 (p.978): "If not provided, this defaults to the same identifier as the SystemVerilog
// subroutine name. In either case, this linkage name shall conform to C identifier syntax. An error
// shall occur if the c_identifier, either directly or indirectly, does not conform to these rules."
// 35.7 (p.982): "For rules describing c_identifier, see 35.4."
TEST_F(DpiDeclarationsIllegalTest, DefaultLinkageNameThatIsNotACIdentifier) {
  GTEST_SKIP() << "HLC accepts an escaped subroutine name that is not a C identifier as the linkage "
                  "name of an import or export (IEEE 1800-2023 35.4, 35.5.4)";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "foo.bar", 38), nullptr) << "import";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "g+", 40), nullptr) << "export";
}

// 35.5.4 (p.978): "For any given c_identifier (whether explicitly defined with c_identifier= or
// automatically determined from the subroutine name), all declarations, regardless of scope, shall
// have exactly the same type signature." Both modules import sg, once with an int and once with a
// real argument; which of the two is reported is not specified.
TEST_F(DpiDeclarationsIllegalTest, SameLinkageNameWithDifferentSignatures) {
  GTEST_SKIP() << "HLC accepts two imports of one linkage name with different argument types in "
                  "different modules (IEEE 1800-2023 35.5.4)";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "sg"), nullptr);
}

// 35.5.4 (p.978): "The qualifier ref cannot be used in import declarations." Syntax 35-1 footnote 27
// (p.977): "class types cannot be passed at all". 35.5.6 (p.979): "The following SystemVerilog types
// are the only permitted types for formal arguments of import and export subroutines" (event is not
// one of them). 35.5.6.1 (p.980): "an unsized dimension shall be the sole packed dimension of a
// formal argument."
TEST_F(DpiDeclarationsIllegalTest, ForbiddenFormalArguments) {
  GTEST_SKIP() << "HLC accepts a ref, a class-type and an event formal argument and an unsized packed "
                  "dimension next to a sized one in an import (IEEE 1800-2023 35.5.4, 35.5.6, "
                  "35.5.6.1)";
  EXPECT_NE(findEvent(EventType::IllegalDpiArgument, "a", 52), nullptr) << "ref argument";
  EXPECT_NE(findEvent(EventType::IllegalDpiArgument, "obj", 53), nullptr) << "class-type argument";
  EXPECT_NE(findEvent(EventType::IllegalDpiArgument, "e", 54), nullptr) << "event argument";
  EXPECT_NE(findEvent(EventType::IllegalDpiArgument, "a", 55), nullptr) << "bit [] [3:0]";
}

// 35.5.4 (p.977): "multiple imports of the same subroutine name into the same scope are forbidden."
TEST_F(DpiDeclarationsIllegalTest, SameSubroutineImportedTwiceInOneScope) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedTaskFunc, "ti", 60), nullptr);
}

// 35.7 (p.982): "such functions shall adhere to the same restrictions on argument types and results
// as imposed on imported functions. It is an error to export a function that does not satisfy such
// constraints." 35.5.6.1 (p.980): "Exported SystemVerilog functions cannot have formal arguments
// specified as open arrays." 35.5.5 (p.979): "The same restrictions apply for the result types of
// exported functions."
TEST_F(DpiDeclarationsIllegalTest, ExportOfFunctionWithForbiddenTypes) {
  GTEST_SKIP() << "HLC accepts the export of a function with an open-array argument, a packed-vector "
                  "result or a class-type argument (IEEE 1800-2023 35.5.5, 35.5.6.1, 35.7)";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "eo", 65), nullptr) << "open-array argument";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "er", 67), nullptr) << "logic [7:0] result";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "ec", 69), nullptr) << "class-type argument";
}

// 35.7 (p.982): "Only one export declaration per function is allowed in a given scope."
TEST_F(DpiDeclarationsIllegalTest, FunctionExportedTwiceInOneScope) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedTaskFunc, "et2", 75), nullptr);
}

// 35.4 (p.973): "Multiple export declarations with the same c_identifier in the same scope are
// forbidden." 35.7 (p.982): "No two functions in the same SystemVerilog scope can be exported with
// the same explicit or implicit c_identifier."
TEST_F(DpiDeclarationsIllegalTest, TwoFunctionsExportedWithOneCIdentifier) {
  GTEST_SKIP() << "HLC accepts two functions exported with the same c_identifier in one module "
                  "(IEEE 1800-2023 35.4, 35.7)";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "eb", 82), nullptr);
}

// 35.7 (p.982): "Export declarations are allowed to occur only in the scope in which the function
// being exported is defined." pf is defined in package p_other and only imported into the module.
TEST_F(DpiDeclarationsIllegalTest, ExportOutsideTheDefiningScope) {
  GTEST_SKIP() << "HLC does not report the export of a function defined in another scope (IEEE "
                  "1800-2023 35.7)";
  EXPECT_NE(findEvent(EventType::IllegalDpiDeclaration, "pf", 91), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
