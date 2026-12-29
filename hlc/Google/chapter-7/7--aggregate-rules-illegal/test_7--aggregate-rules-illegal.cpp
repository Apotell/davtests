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

// Tests for 7--aggregate-rules-illegal.sv and 7--aggregate-syntax-illegal.sv: declarations,
// assignments and calls that break a "shall", "not allowed" or "error" rule of Clause 7. Every rule
// here is decidable from the source (declared types and dimensions); none needs elaboration.
//
// Checked: an error is reported at the offending declaration, expression or argument (line:column in
// the fixtures).
//
// The cases HLC does not report yet are skipped with the reason, and assert the error the standard
// requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class AggregateRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "7--aggregate-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AggregateRulesIllegalTest, PackedDimensionWithoutPackedKeyword) {
  // 7.2, Syntax 7-2 footnote 17: "When a packed dimension is used with the struct keyword, the packed
  // keyword shall also be used. When a packed dimension is used with the union keyword, the soft
  // and/or packed keyword shall also be used."
  EXPECT_NE(findEvent(EventType::IllegalPackedArrayType, "s_pd", 23, 3), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalPackedArrayType, "u_pd", 24, 3), nullptr);
}

TEST_F(AggregateRulesIllegalTest, SigningOfAnUnpackedStruct) {
  // 7.2.1: "The signing of unpacked structures is not allowed." The syntax only allows signing after
  // packed: struct_union [ packed [ signing ] ].
  EXPECT_NE(findEvent(EventType::ParseError, 23, 9), nullptr);
}

TEST_F(AggregateRulesIllegalTest, MemberDefaultThatIsNotAConstantExpression) {
  GTEST_SKIP() << "HLC accepts a struct member default that refers to a variable (IEEE 1800-2023 7.2.2)";
  // 7.2.2: "The assigned expression shall be a constant expression." -- struct {int a = v; ...}
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 26, 19), nullptr);
}

TEST_F(AggregateRulesIllegalTest, MemberDefaultInAStructContainingAUnion) {
  GTEST_SKIP() << "HLC accepts a member default in an unpacked struct that contains a union (IEEE 1800-2023 7.2.2)";
  // 7.2.2: "Members of unpacked structures containing a union as well as members of packed structures
  // shall not be assigned individual default member values."
  EXPECT_NE(findEvent(EventType::IllegalDefaultValue, 27, 19), nullptr);
}

TEST_F(AggregateRulesIllegalTest, PackedDimensionOnAPredefinedWidthIntegerType) {
  // 7.4.1: "Integer types with predefined widths shall not have packed array dimensions declared."
  // The syntax does not allow a packed dimension after an integer_atom_type.
  EXPECT_NE(findEvent(EventType::ParseError, 24, 6), nullptr) << "int [3:0]";
  EXPECT_NE(findEvent(EventType::ParseError, 25, 7), nullptr) << "byte [1:0]";
  EXPECT_NE(findEvent(EventType::ParseError, 26, 10), nullptr) << "integer [1:0]";
}

TEST_F(AggregateRulesIllegalTest, PackedArrayAssignedToUnpackedArrayWithoutCast) {
  GTEST_SKIP() << "HLC accepts a packed array assigned to an unpacked array without a cast (IEEE 1800-2023 7.6)";
  // 7.6: "A packed array cannot be directly assigned to an unpacked array without an explicit cast."
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 45, 10), nullptr);
}

TEST_F(AggregateRulesIllegalTest, FixedSizeArrayAssignedFromADifferentSize) {
  GTEST_SKIP() << "HLC accepts int A[10:1] = int C[24:1] (IEEE 1800-2023 7.6)";
  // 7.6: "If the target is a fixed-size array or a slice, the source array shall have the same number
  // of elements as the target." -- A = C; // type check error: different sizes
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 46, 9), nullptr);
}

TEST_F(AggregateRulesIllegalTest, IncompatibleArrayArguments) {
  GTEST_SKIP() << "HLC accepts array actuals that do not match the formal's array type (IEEE 1800-2023 7.7)";
  // 7.7, the actuals of task fun(int a[3:1][3:1]):
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 47, 9), nullptr) << "logic b[3:1][3:1]: incompatible element type";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 48, 9), nullptr) << "event b[3:1][3:1]: incompatible type";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 49, 9), nullptr) << "int b[3:1]: incompatible number of dimensions";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 50, 9), nullptr) << "int b[3:1][4:1]: incompatible size (3 vs. 4)";
}

TEST_F(AggregateRulesIllegalTest, TraversalMethodsOnAWildcardIndexArray) {
  GTEST_SKIP() << "HLC accepts first/last/next/prev on a wildcard-indexed associative array "
                  "(IEEE 1800-2023 7.9.4-7.9.7)";
  // 7.9.4, 7.9.5, 7.9.6, 7.9.7: "Associative arrays that specify a wildcard index type shall not be
  // allowed."
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "wa", 51, 10), nullptr) << "first";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "wa", 52, 10), nullptr) << "last";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "wa", 53, 10), nullptr) << "next";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "wa", 54, 10), nullptr) << "prev";
}

TEST_F(AggregateRulesIllegalTest, IndexLocatorMethodsOnAWildcardIndexArray) {
  GTEST_SKIP() << "HLC accepts index locator methods on a wildcard-indexed associative array "
                  "(IEEE 1800-2023 7.8.1, 7.12.1)";
  // 7.8.1: "Associative arrays that specify a wildcard index type shall not be used in a foreach loop
  // ... nor with an array manipulation method (see 7.12) that returns an index value or array of
  // values." 7.12.1, index locator methods: "Associative arrays that specify a wildcard index type
  // shall not be allowed."
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "wa", 55, 9), nullptr) << "find_index";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "wa", 56, 9), nullptr) << "find_first_index";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "wa", 57, 9), nullptr) << "unique_index";
}

TEST_F(AggregateRulesIllegalTest, IndexQueryOnAWildcardIndexArray) {
  GTEST_SKIP() << "HLC does not report item.index on a wildcard-indexed associative array (IEEE 1800-2023 7.12.4)";
  // 7.12.4: "Associative arrays that specify a wildcard index type shall not be allowed."
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, 58, 31), nullptr);
}

TEST_F(AggregateRulesIllegalTest, AssociativeArrayAssignedAcrossIndexTypesOrArrayKinds) {
  GTEST_SKIP() << "HLC accepts assignments between associative arrays of different index types and "
                  "between associative and fixed-size arrays (IEEE 1800-2023 7.9.9)";
  // 7.9.9: "Associative arrays can be assigned only to another associative array of a compatible type
  // and with the same index type. Other types of arrays cannot be assigned to an associative array,
  // nor can associative arrays be assigned to other types of arrays, whether fixed-size or dynamic."
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 59, 12), nullptr) << "aa_s = aa_i";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 60, 10), nullptr) << "fx = aa_s";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 61, 12), nullptr) << "aa_s = fx";
}

TEST_F(AggregateRulesIllegalTest, AssociativeArrayPassedToAFixedSizeFormal) {
  GTEST_SKIP() << "HLC accepts an associative array passed to a fixed-size array formal (IEEE 1800-2023 7.9.10)";
  // 7.9.10: "Likewise, associative arrays cannot be passed to subroutines that accept other types of
  // arrays."
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 62, 8), nullptr);
}

TEST_F(AggregateRulesIllegalTest, WithClauseOnShuffle) {
  // 7.12.2: "shuffle() ... Specifying a with clause shall be a compiler error."
  EXPECT_NE(findEvent(EventType::IllegalWithClause, "shuffle", 63, 5), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
