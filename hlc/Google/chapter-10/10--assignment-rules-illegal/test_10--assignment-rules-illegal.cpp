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

// Tests for 10--assignment-rules-illegal.sv: declarations and assignments that break a "shall",
// "illegal", "error" or "not allowed" rule of Clause 10. Every rule here is decided by the source
// (declared types, declared sizes and the assignment as written); none needs elaboration.
//
// Checked: an error is reported at the offending construct (line:column in the fixture).
//
// The cases HLC does not report yet are skipped with the reason, and assert the error the standard
// requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class AssignmentRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "10--assignment-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AssignmentRulesIllegalTest, VectoredAndScalaredNeedAPackedDimension) {
  // 10.3, Syntax 10-1 footnote 16: "When the vectored or scalared keyword is used, there shall be at
  // least one packed dimension." -- wire vectored v_nopk; wire scalared s_nopk;
  EXPECT_NE(findEvent(EventType::IllegalVectoredNet, "v_nopk", 28, 17), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalVectoredNet, "s_nopk", 29, 17), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, SecondNetDeclarationAssignmentToANet) {
  GTEST_SKIP() << "HLC accepts a second declaration of a net with a net declaration assignment "
                  "(IEEE 1800-2023 10.3.1, 6.5)";
  // 10.3.1: "Because a net can be declared only once, only one net declaration assignment can be
  // made for a particular net." 6.5: "it shall be illegal to redeclare a name already declared by a
  // net, variable, or other declaration." -- wire nd = a; wire nd = b;
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "nd", 31, 8), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, VariableDeclaredAfterItsContinuousAssignment) {
  GTEST_SKIP() << "HLC accepts a variable declared after the continuous assignment to it "
                  "(IEEE 1800-2023 10.3.2)";
  // 10.3.2: "Variables shall be explicitly declared prior to the continuous assignment statement."
  // -- assign late_v = a; logic late_v;
  EXPECT_NE(findEvent(EventType::UsedBeforeDeclared, "late_v", 32, 10), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, NonblockingAssignmentToADynamicallySizedArrayElement) {
  GTEST_SKIP() << "HLC accepts a nonblocking assignment to an element of a dynamic array or a queue "
                  "(IEEE 1800-2023 10.4.2)";
  // 10.4.2: "It shall be illegal to make nonblocking assignments to automatic variables or to
  // elements of dynamically sized array variables." 6.24.3: "Dynamically sized arrays (dynamic,
  // associative, or queues)". -- dyn[0] <= 1; que[0] <= 1;
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, 38, 5), nullptr) << "dynamic array element";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, 39, 5), nullptr) << "queue element";
}

TEST_F(AssignmentRulesIllegalTest, ConstantPatternWithAVariableMember) {
  // 10.9, Syntax 10-5 footnote 37: "In a constant_assignment_pattern_expression, all member
  // expressions shall be constant expressions." -- localparam int LP[2] = '{ix, 1};
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "ix", 41, 28), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, ArrayPatternBracesDoNotMatchTheDimensions) {
  GTEST_SKIP() << "HLC accepts a flat array assignment pattern for a two-dimensional array "
                  "(IEEE 1800-2023 10.9.1)";
  // 10.9.1: "The expressions shall match element for element, and the braces shall match the array
  // dimensions." -- int sq[2][2] = '{1, 2, 3, 4};
  EXPECT_NE(findEvent(EventType::AssignmentPatternShapeMismatch, 42, 18), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, ArrayPatternDefaultNotCastableToTheElementType) {
  GTEST_SKIP() << "HLC accepts a class handle as the default value of an int array pattern "
                  "(IEEE 1800-2023 10.9.1)";
  // 10.9.1: the default value "shall be castable to the type of the element or subarray; otherwise,
  // an error is generated." 6.22.5: class handles are type incompatible with all other types.
  // -- int dc[2] = '{default: h};
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 44, 26), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, ArrayPatternLeavesAnElementUncovered) {
  GTEST_SKIP() << "HLC accepts an array assignment pattern that gives no value to an element "
                  "(IEEE 1800-2023 10.9.1)";
  // 10.9.1: "Every element shall be covered by one of these rules." -- int nc[3] = '{0: 1, 1: 2};
  EXPECT_NE(findEvent(EventType::AssignmentPatternShapeMismatch, 45, 15), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, StructurePatternLeavesAMemberUncovered) {
  GTEST_SKIP() << "HLC accepts a structure assignment pattern that gives no value to a member "
                  "(IEEE 1800-2023 10.9.2)";
  // 10.9.2: "Every member shall be covered by one of these rules." -- st_t s_miss = '{x: 1};
  EXPECT_NE(findEvent(EventType::UnmatchedFieldInPatternAssign, "y", 47, 17), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, StructurePatternNamesANestedMember) {
  GTEST_SKIP() << "HLC accepts a member key naming a member of a nested structure "
                  "(IEEE 1800-2023 10.9.2)";
  // 10.9.2: "The named member shall be at the top level of the structure; a member with the same
  // name in some level of substructure shall not be set." -- nst_t s_sub = '{a: 1, b: 2};
  EXPECT_NE(findEvent(EventType::UndefinedPatternKey, "b", 49, 25), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, StructurePatternValueNotCastableToTheMember) {
  GTEST_SKIP() << "HLC accepts a class handle as the value of an int member in a structure pattern "
                  "(IEEE 1800-2023 10.9.2)";
  // 10.9.2: "The value shall be castable to the member type and is evaluated in the context of an
  // assignment to the named member; otherwise, an error is generated." -- '{x: h, y: 1}
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 50, 22), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, UnpackedArrayConcatenationItemOfAnotherType) {
  GTEST_SKIP() << "HLC accepts a string item in an unpacked array concatenation to an int array "
                  "(IEEE 1800-2023 10.10)";
  // 10.10: "An item of any other type, or an item that has no self-determined type, shall be
  // illegal" -- int ua[2]; ua = {1, str}; where str is a string.
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 55, 14), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, UnpackedArrayConcatenationSizeDiffersFromTheTarget) {
  GTEST_SKIP() << "HLC accepts an unpacked array concatenation of two elements to a fixed-size "
                  "array of three (IEEE 1800-2023 10.10)";
  // 10.10: "It shall be an error if the size of the resulting array differs from the number of
  // elements in a fixed-size target." -- int ua3[1:3]; ua3 = {1, 2};
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 56, 11), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, AliasMembersOfDifferentSizes) {
  GTEST_SKIP() << "HLC accepts an alias of an 8-bit net to a 4-bit net (IEEE 1800-2023 10.11)";
  // 10.11: "each member shall be the same size ... Any violation of these rules shall be considered
  // a fatal error." -- alias w8 = w4;
  EXPECT_NE(findEvent(EventType::IllegalAlias, 61, 14), nullptr);
}

TEST_F(AssignmentRulesIllegalTest, SameAliasSpecifiedTwice) {
  GTEST_SKIP() << "HLC accepts the same alias given twice (IEEE 1800-2023 10.11)";
  // 10.11: "it is not allowed to specify an alias from an individual signal to itself or to specify
  // a given alias more than once." -- alias x8 = y8; alias y8 = x8;
  EXPECT_NE(findEvent(EventType::IllegalAlias, 63, 3), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
