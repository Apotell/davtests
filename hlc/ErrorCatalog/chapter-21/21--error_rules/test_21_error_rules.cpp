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

// Tests for the IEEE 1800-2023 Clause 21 (Input/output system tasks) error
// scenarios catalogued in sv_error_catalog_Latest.xlsx / docs/error_catalog.xml
// (rows 754, 755, 762, 765, 779, 780, 781, 782, 786).
//
// Scope, fixture layout and test shapes follow the Clause 3 file in this same
// suite; see hlc/ErrorCatalog/chapter-3 for the rationale.
//
// Behaviour observed while writing this file (hlc.exe -d db over the fixture):
// 21--error_rules.sv compiles with no errors, no warnings and no syntax errors
// at all; both original modules are built. Neither of rows 754/755 is checked
// in HLC today.
//
// Both original rules require looking inside a string literal argument of a
// display/write task, which is why both rows are catalogued COMP rather than
// PARSE: the literal is a single token to the parser, and its contents are
// only meaningful once the call's argument list is known.
//
// Rows 762, 765, 779, 780, 781, 782 and 786 were merged in from a sibling
// snapshot of this same catalog file. Most are not yet implemented in HLC's
// Linter and are marked GTEST_SKIP() accordingly -- see each test's own
// comment.
//
// Second suite, IoCallRulesIllegalTest (fixture 21--io-call-rules-illegal.hlc, source
// tests/Google/chapter-21/21--io-call-rules-illegal.sv): more Clause 21 input and output calls that
// break a rule of the standard, each checked at the offending argument or call.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class Chapter21ErrorRulesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "21--error_rules.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// --- row 754: every specifier needs an argument (21.2.1) --------------------

TEST_F(Chapter21ErrorRulesTest, Row754_FormatSpecifierWithoutAnArgumentIsRejected) {
  // catalog row 754 | 21.2.1 | COMP
  // "For each % character that appears in a string literal argument, except
  // for %m, %l, and %%, a corresponding expression argument shall be supplied
  // after the string literal." The literal on line 13 carries two %d and only
  // one argument follows it. %m, %l and %% take no argument and must not be
  // counted -- that exemption is what separates this rule from a naive
  // percent-count.
  EXPECT_NE(findEvent(EventType::FormatArgumentMismatch, "r754_m", 13, 11), nullptr)
      << "each format specifier needs a corresponding argument (IEEE 1800-2023 21.2.1)";
}

// --- row 755: undefined format specifiers (21.2.1.1) ------------------------

TEST_F(Chapter21ErrorRulesTest, Row755_UndefinedFormatSpecifierIsRejected) {
  // catalog row 755 | 21.2.1.1 | COMP
  // "It shall be an error if an undefined format specifier appears in a string
  // literal argument." Table 21-1 defines the set; %q is not in it. The
  // literal is on line 21.
  EXPECT_NE(findEvent(EventType::IllegalFormatSpecifier, "r755_m", 21, 11), nullptr)
      << "%q is not a defined format specifier (IEEE 1800-2023 21.2.1.1, Table 21-1)";
}

// --- row 762: $fopen's type argument must be one of Table 21-6's forms (21.3.1) ---

TEST_F(Chapter21ErrorRulesTest, Row762_FopenTypeMustBeATable21_6Form) {
  // catalog row 762 | 21.3.1 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 21.3.1)";
  // The type argument of $fopen shall contain a character string of one of
  // the forms listed in Table 21-6 (r, rb, w, wb, a, ab, r+, ...). r762_m
  // calls "fd = $fopen("f.txt", "q");" -- "q" is not one of those forms.
  EXPECT_NE(findEvent(EventType::ValueOutOfRange, "r762_m"), nullptr)
      << "$fopen's type argument must be one of Table 21-6's forms (IEEE 1800-2023 21.3.1)";
}

// --- row 765: $sformat argument count must match its format specifiers (21.3.3) ---

TEST_F(Chapter21ErrorRulesTest, Row765_SformatArgumentCountMustMatchFormatSpecifiers) {
  // catalog row 765 | 21.3.3 | COMP
  // If not enough arguments are supplied for the format specifiers in
  // $sformat's format_string, or too many are supplied, a warning shall be
  // issued (an implementation may instead issue a compile-time error).
  // r765_m calls "$sformat(s, "%d %d", 1);" -- one argument for two %d
  // specifiers.
  EXPECT_NE(findEvent(EventType::FormatArgumentMismatch, "r765_m"), nullptr)
      << "$sformat's argument count must match its format string's specifiers (IEEE 1800-2023 21.3.3)";
}

// --- row 779: $dumpvars cannot dump a part-select or expression (21.7.2) ----

TEST_F(Chapter21ErrorRulesTest, Row779_DumpvarsCannotDumpPartSelectOrExpression) {
  // catalog row 779 | 21.7.2 | COMP
  // The VCD format provides no mechanism to dump part of a vector or to dump
  // an expression; only whole variables and module scopes may be named as
  // $dumpvars arguments. r779_m calls "$dumpvars(0, v[8:15]);", a
  // part-select of v.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "v"), nullptr)
      << "$dumpvars can only be given whole variables or module scopes, not a part-select (IEEE 1800-2023 21.7.2)";
}

// --- row 780: $dumpports's scope_list must contain only module_identifiers (21.7.3.1) ---

TEST_F(Chapter21ErrorRulesTest, Row780_DumpportsScopeListMustContainOnlyModuleIdentifiers) {
  // catalog row 780 | 21.7.3.1 | COMP
  // The scope_list argument of $dumpports shall consist only of
  // module_identifiers; variables are not allowed. r780_m calls
  // "$dumpports(v, "ports.vcd");" where v is a plain logic variable.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "v"), nullptr)
      << "$dumpports's scope_list must contain only module_identifiers, not variables (IEEE 1800-2023 21.7.3.1)";
}

// --- row 781: $dumpports scope_list entries cannot be string literals (21.7.3.1) ---

TEST_F(Chapter21ErrorRulesTest, Row781_DumpportsScopeListEntryCannotBeStringLiteral) {
  // catalog row 781 | 21.7.3.1 | COMP
  // String literals are not allowed for the module_identifier entries of the
  // $dumpports scope_list. r781_m calls
  // "$dumpports("testbench.DUT", "ports.vcd");", naming the module scope as
  // a string literal.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r781_m"), nullptr)
      << "a $dumpports scope_list entry cannot be written as a string literal (IEEE 1800-2023 21.7.3.1)";
}

// --- row 782: an omitted $dumpports scope_list still requires a leading comma (21.7.3.1) ---

TEST_F(Chapter21ErrorRulesTest, Row782_OmittedDumpportsScopeListRequiresLeadingComma) {
  // catalog row 782 | 21.7.3.1 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 21.7.3.1)";
  // If the first argument of $dumpports is null, a comma shall still be used
  // before specifying the second argument. r782_m calls
  // "$dumpports("ports.vcd");" -- a well-formed one-argument call whose sole
  // argument is not a module scope, since the intended filename argument
  // requires the omitted first (scope_list) position to be written with its
  // leading comma.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "r782_m"), nullptr)
      << "$dumpports's sole argument here is not a legal module scope (IEEE 1800-2023 21.7.3.1)";
}

// --- row 786: $dumpportslimit's filesize argument is required (21.7.3.4) ----

TEST_F(Chapter21ErrorRulesTest, Row786_DumpportslimitFilesizeArgumentIsRequired) {
  // catalog row 786 | 21.7.3.4 | COMP
  GTEST_SKIP() << "not yet implemented in HLC's Linter (IEEE 1800-2023 21.7.3.4)";
  // The filesize integer argument of $dumpportslimit is required; it may not
  // be omitted. r786_m calls "$dumpportslimit(, "ports.vcd");" with an
  // empty first argument.
  EXPECT_NE(findEvent(EventType::MissingArgument, "r786_m"), nullptr)
      << "$dumpportslimit's filesize argument is required and may not be omitted (IEEE 1800-2023 21.7.3.4)";
}

// -------------------------------------------------------------------------------------------------
// Tests for 21--io-call-rules-illegal.sv: calls of Clause 21 input and output system tasks and
// functions that break a rule of the standard. Every rule here is decidable from the source
// (declared types, literal format strings, the arguments as written); none needs simulation or
// elaboration.
//
// Checked: an error is reported at the offending argument (or, for a wrong number of arguments, at
// the call) -- line:column in the fixture.
//
// HLC reports none of these today: each test is skipped with the reason, and asserts the error
// the standard requires.

class IoCallRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "21--io-call-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IoCallRulesIllegalTest, UnpackedArrayWithoutFormatSpecification) {
  GTEST_SKIP() << "HLC accepts an unpacked int array with no format specification in $display (IEEE 1800-2023 "
                  "21.2.1.1)";
  // 21.2.1.1: "An expression argument of any other unpacked data type that has no corresponding
  // format specification shall be illegal." -- $display(uarr);
  EXPECT_NE(findEvent(EventType::FormatArgumentMismatch, 32, 14), nullptr);
}

TEST_F(IoCallRulesIllegalTest, UnpackedStructWithoutFormatSpecification) {
  GTEST_SKIP() << "HLC accepts an unpacked structure with no format specification in $display (IEEE 1800-2023 "
                  "21.2.1.1)";
  // 21.2.1.1 (same sentence) -- $display(us);
  EXPECT_NE(findEvent(EventType::FormatArgumentMismatch, 33, 14), nullptr);
}

TEST_F(IoCallRulesIllegalTest, IntegerSpecifierWithAnUnpackedArray) {
  GTEST_SKIP() << "HLC accepts %d with an unpacked array argument (IEEE 1800-2023 21.2.1.1)";
  // 21.2.1.1: the integer format specifiers "shall not be used with any unpacked aggregate type."
  // -- $display("%d", uarr);
  EXPECT_NE(findEvent(EventType::FormatArgumentMismatch, 34, 20), nullptr);
}

TEST_F(IoCallRulesIllegalTest, NegativeFieldWidth) {
  GTEST_SKIP() << "HLC accepts a field width written with a minus sign (IEEE 1800-2023 21.2.1.2)";
  // 21.2.1.2: "The field width shall be a non-negative decimal integer constant." -- "%-3d"
  EXPECT_NE(findEvent(EventType::IllegalFormatSpecifier, 35, 14), nullptr);
}

TEST_F(IoCallRulesIllegalTest, StrengthFormatWithAVector) {
  GTEST_SKIP() << "HLC accepts %v with a vector net argument (IEEE 1800-2023 21.2.1.4)";
  // 21.2.1.4: "For each %v specification that appears in a string literal, a corresponding scalar
  // reference shall follow the string literal in the argument list." -- wvec is 4 bits wide.
  EXPECT_NE(findEvent(EventType::FormatArgumentMismatch, 36, 20), nullptr);
}

TEST_F(IoCallRulesIllegalTest, SwriteToAConstant) {
  GTEST_SKIP() << "HLC accepts a constant as the first argument of $swrite (IEEE 1800-2023 21.3.3)";
  // 21.3.3: "The first argument to $swrite shall be a variable of integral, unpacked array of byte,
  // or string data types" -- $swrite(5, "x");
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 37, 13), nullptr);
}

TEST_F(IoCallRulesIllegalTest, SwriteToARealVariable) {
  GTEST_SKIP() << "HLC accepts a real variable as the first argument of $swrite (IEEE 1800-2023 21.3.3)";
  // 21.3.3 (same sentence) -- $swrite(rv, "x"); rv is real.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 38, 13), nullptr);
}

TEST_F(IoCallRulesIllegalTest, ScanIntegerSpecifierIntoAnUnpackedArray) {
  GTEST_SKIP() << "HLC accepts %d reading into an unpacked array in $sscanf (IEEE 1800-2023 21.3.4.3)";
  // 21.3.4.3: the integer format specifiers "shall not be used with any unpacked aggregate data
  // type." -- code = $sscanf(str, "%d", uarr);
  EXPECT_NE(findEvent(EventType::FormatArgumentMismatch, 39, 31), nullptr);
}

TEST_F(IoCallRulesIllegalTest, ReadmemIntoAStringIndexedAssociativeArray) {
  GTEST_SKIP() << "HLC accepts $readmemh into an associative array with a string index (IEEE 1800-2023 21.4.1)";
  // 21.4.1: "When loading associative arrays, indices shall be of integral types."
  EXPECT_NE(findEvent(EventType::IllegalAssocIndexType, 40, 24), nullptr);
}

TEST_F(IoCallRulesIllegalTest, WritememFromAStringIndexedAssociativeArray) {
  GTEST_SKIP() << "HLC accepts $writememh from an associative array with a string index (IEEE 1800-2023 21.5.3)";
  // 21.5.3: "associative arrays shall have indices of integral types in order to be legal arguments
  // to the $writememb and $writememh calls."
  EXPECT_NE(findEvent(EventType::IllegalAssocIndexType, 41, 25), nullptr);
}

TEST_F(IoCallRulesIllegalTest, ValuePlusargsWithAnInvalidFormat) {
  GTEST_SKIP() << "HLC accepts %c in the user string of $value$plusargs (IEEE 1800-2023 21.6)";
  // 21.6: "The following are the only valid format strings": %d, %o, %h, %x, %b, %e, %f, %g, %s.
  EXPECT_NE(findEvent(EventType::IllegalFormatSpecifier, 42, 25), nullptr);
}

TEST_F(IoCallRulesIllegalTest, DumpportsScopeRepeated) {
  GTEST_SKIP() << "HLC accepts the same scope twice in the scope list of $dumpports (IEEE 1800-2023 21.7.3.1)";
  // 21.7.3.1: "Each scope specified in the scope_list shall be unique." -- $dumpports(top, top, ...)
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 43, 21), nullptr);
}

TEST_F(IoCallRulesIllegalTest, WrongNumberOfArguments) {
  GTEST_SKIP() << "HLC accepts Clause 21 system calls with fewer or more arguments than their syntax gives (IEEE "
                  "1800-2023 21.2.3, 21.3.1, 21.3.4, 21.3.8, 21.4, 21.7.1.3)";
  // Syntax 21-4: $fclose ( fd ) ;
  EXPECT_NE(findEvent(EventType::MissingArgument, 44, 5), nullptr);
  EXPECT_NE(findEvent(EventType::TooManyArguments, 45, 5), nullptr);
  // Syntax 21-11: $feof ( fd )
  EXPECT_NE(findEvent(EventType::MissingArgument, 46, 12), nullptr);
  // Syntax 21-7: $fgetc ( fd )
  EXPECT_NE(findEvent(EventType::TooManyArguments, 47, 12), nullptr);
  // Syntax 21-12: $readmemh ( filename , memory_name [ , start_addr [ , finish_addr ] ] ) ;
  EXPECT_NE(findEvent(EventType::MissingArgument, 48, 5), nullptr);
  // Syntax 21-3: $monitoron ;
  EXPECT_NE(findEvent(EventType::TooManyArguments, 49, 5), nullptr);
  // Syntax 21-16: $dumpoff ;
  EXPECT_NE(findEvent(EventType::TooManyArguments, 50, 5), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
