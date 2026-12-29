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

// Tests for 6--data-object-rules-illegal.sv: declarations and uses that break a "shall" or "is an
// error" rule of Clause 6. Every rule here is decidable from the source; none needs elaboration.
//
// Checked: an error is reported at the offending item (line:column in the fixture). When the
// standard forbids a pair of writes, either write may carry the error.
//
// HLC reports only the undefined forward typedef today: every other test is skipped with the
// reason, and asserts the error the standard requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class DataObjectRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6--data-object-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DataObjectRulesIllegalTest, InitializerAndContinuousAssignment) {
  GTEST_SKIP() << "HLC accepts a continuous assignment to a variable declared with an initializer (IEEE 1800-2023 6.5)";
  // 6.5: "it shall be an error to have multiple continuous assignments or a mixture of procedural
  // and continuous assignments writing to any term ..." and "a declared variable initialization ...
  // is considered a procedural assignment." -- int init_v = 0; assign init_v = 1;
  EXPECT_TRUE((findEvent(EventType::MultipleAssigningProcesses, "init_v", 38, 7) != nullptr) ||
              (findEvent(EventType::MultipleAssigningProcesses, "init_v", 39, 10) != nullptr));
}

TEST_F(DataObjectRulesIllegalTest, AssignmentToAVariableOnAnOutputPort) {
  GTEST_SKIP() << "HLC accepts a continuous assignment to a variable connected to an output port of an instance "
                  "(IEEE 1800-2023 6.5)";
  // 6.5: "A continuous assignment shall be implied when a variable is connected to the output port
  // of an instance. This makes additional procedural or continuous assignments to a variable
  // connected to the output port of an instance illegal." -- assign out_v = 1'b0;
  EXPECT_TRUE((findEvent(EventType::MultipleContAssign, "out_v", 41, 20) != nullptr) ||
              (findEvent(EventType::MultipleContAssign, "out_v", 42, 10) != nullptr));
}

TEST_F(DataObjectRulesIllegalTest, ResolutionFunctionArgumentIsNotADynamicArray) {
  GTEST_SKIP() << "HLC accepts a resolution function whose argument is not a dynamic array (IEEE 1800-2023 6.6.7)";
  // 6.6.7: "A user-defined resolution function for a net of a user-defined nettype with a data type
  // T shall be a function with a return type of T and a single input argument whose type is a
  // dynamic array of elements of type T." -- function automatic T res_one(input T d);
  EXPECT_NE(findEvent(EventType::IllegalNettypeResolutionFunction, "one_res_nt", 27, 11), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, UnknownBitInARangeBound) {
  GTEST_SKIP() << "HLC accepts an x bit in a vector range bound (IEEE 1800-2023 6.9.1)";
  // 6.9.1: "It shall be illegal for them to contain any unknown (x) or high-impedance (z) bits."
  // -- logic [1'bx:0] xr;
  EXPECT_NE(findEvent(EventType::IllegalXZValue, 43, 10), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, ChandleInAContinuousAssignment) {
  GTEST_SKIP() << "HLC accepts a chandle in a continuous assignment (IEEE 1800-2023 6.14)";
  // 6.14: "Chandles shall not be used as follows: ... In continuous assignments" -- assign ch2 = ch;
  EXPECT_NE(findEvent(EventType::IllegalChandleUse, 46, 16), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, ChandleAssignedToAnInt) {
  GTEST_SKIP() << "HLC accepts a chandle assigned to an int variable (IEEE 1800-2023 6.14)";
  // 6.14: "Chandles shall not be assigned to variables of any other type." -- ci = ch;
  EXPECT_NE(findEvent(EventType::IllegalChandleUse, 48, 10), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, ChandleInAnEventExpression) {
  GTEST_SKIP() << "HLC accepts a chandle in an event expression (IEEE 1800-2023 6.14)";
  // 6.14: "Chandles shall not be used as follows: ... In sensitivity lists or event expressions"
  // -- @(ch);
  EXPECT_NE(findEvent(EventType::IllegalChandleUse, 49, 7), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, DuplicateEnumValue) {
  GTEST_SKIP() << "HLC accepts two enumeration names with the same value (IEEE 1800-2023 6.19)";
  // 6.19: "It shall be an error to set two values to the same name or to set the same value to two
  // names, regardless of whether the values are set explicitly or by automatic incrementing." --
  // enum {da = 0, db = 7, dc, dd = 8}: dc and dd are both 8.
  EXPECT_NE(findEvent(EventType::DuplicateEnumValue, 51, 29), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, AutomaticIncrementPastTheBaseType) {
  GTEST_SKIP() << "HLC accepts an enumeration name whose implicit value does not fit the base type "
                  "(IEEE 1800-2023 6.19)";
  // 6.19: "It shall be an error to automatically increment the maximum representable value of the
  // enum." -- "Error in c declaration, requires at least 2 bits: enum bit [0:0] {a,b,c}"
  EXPECT_NE(findEvent(EventType::EnumValueOutOfRange, 52, 27), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, EnumValueOutsideTheBaseType) {
  GTEST_SKIP() << "HLC accepts an enumeration value outside the range of the base type (IEEE 1800-2023 6.19)";
  // 6.19: "Any enumeration encoding value that is outside the representable range of the enum base
  // type shall be an error." -- enum bit [3:0] {va = 20}
  EXPECT_NE(findEvent(EventType::EnumValueOutOfRange, 53, 19), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, HierarchicalNameInAParameterValue) {
  GTEST_SKIP() << "HLC accepts a hierarchical name in a parameter value (IEEE 1800-2023 6.20.2)";
  // 6.20.2: "A value parameter (parameter, localparam, or specparam) can only be set to an
  // expression of literals, value parameters or local parameters, genvars, enumerated names, or a
  // constant function of these. ... Hierarchical names are not allowed." -- parameter int hp = u_sub.P;
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 55, 22), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, HierarchicalReferenceInATypeOperator) {
  GTEST_SKIP() << "HLC accepts a hierarchical reference in a type operator (IEEE 1800-2023 6.23)";
  // 6.23: "The expression shall not be evaluated and shall not contain any hierarchical references
  // or references to elements of dynamic objects." -- var type(u_sub.x) tv1;
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 57, 12), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, DynamicElementInATypeOperator) {
  GTEST_SKIP() << "HLC accepts an element of a queue in a type operator (IEEE 1800-2023 6.23)";
  // 6.23: same sentence -- var type(dq[0]) tv2; where dq is a queue.
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 58, 12), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, ZeroSizeCast) {
  GTEST_SKIP() << "HLC accepts a size cast of size zero (IEEE 1800-2023 6.24.1)";
  // 6.24.1: "It shall be an error if the size specified is zero or negative." -- cv = 0'(cv);
  EXPECT_NE(findEvent(EventType::NonPositiveValue, 62, 10), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, NegativeSizeCast) {
  GTEST_SKIP() << "HLC accepts a size cast with a negative size (IEEE 1800-2023 6.24.1)";
  // 6.24.1: same sentence -- cv = NEG'(cv); where NEG is -1.
  EXPECT_NE(findEvent(EventType::NonPositiveValue, 63, 10), nullptr);
}

TEST_F(DataObjectRulesIllegalTest, ForwardTypedefNeverDefined) {
  // 6.18: "The actual data type definition of a forward typedef declaration shall be resolved within
  // the same local scope or generate block. It shall be an error if the type_identifier does not
  // resolve to a data type." -- typedef enum fwd_t; with no definition in module top.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "fwd_t", 65, 3), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
