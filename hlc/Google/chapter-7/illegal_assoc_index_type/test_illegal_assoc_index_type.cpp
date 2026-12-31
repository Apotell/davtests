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

// IEEE 1800-2023 Sec 7.8: "It shall be illegal for the index_type of an associative array declaration
// to declare a type". Sec 7.8.5: the index type shall have equality defined, so real, shortreal and
// a type containing one are illegal. int, string, a class, *, and a typedef of an integral struct are
// legal. Sec 7.8.1: a wildcard index shall be integral, and a wildcard-indexed array cannot be used in a
// foreach loop or with a method that returns an index; Sec 7.9.4-7.9.7, 7.12.1 and 7.12.4 do not allow
// it with the traversal methods, the locator methods or the index method. Sec 7.8.2, 7.8.3: a string
// index takes only a string, a class index only that class. Sec 7.9.8: a traversal argument is
// assignment compatible with the index type.
// Arguments: illegal_assoc_index_type.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalAssocIndexTypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_assoc_index_type.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalAssocIndexTypeTest, ReportsInlineStruct) {
  EXPECT_NE(findEvent(EventType::IllegalAssocIndexType, "struct", 23, 10), nullptr)
      << "the index type declares a struct";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsReal) {
  EXPECT_NE(findEvent(EventType::IllegalAssocIndexType, "real", 24, 10), nullptr) << "real index type";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsShortreal) {
  EXPECT_NE(findEvent(EventType::IllegalAssocIndexType, "shortreal", 25, 10), nullptr)
      << "shortreal index type";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsTypeContainingReal) {
  EXPECT_NE(findEvent(EventType::IllegalAssocIndexType, "Rt", 26, 10), nullptr)
      << "Rt contains a real member";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsInlineEnum) {
  EXPECT_NE(findEvent(EventType::IllegalAssocIndexType, "enum", 32, 11), nullptr)
      << "the index type declares an enum";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsIntegerIndexOfStringIndexedArray) {
  EXPECT_NE(findEvent(EventType::IllegalIndexExpression, "a6", 39, 5), nullptr) << "a6 takes a string index";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsIndexOfOtherTypeOnClassIndexedArray) {
  EXPECT_NE(findEvent(EventType::IllegalIndexExpression, "a7", 40, 5), nullptr) << "d is not a C";
  EXPECT_NE(findEvent(EventType::IllegalIndexExpression, "a7", 41, 5), nullptr) << "3 is not a C";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsRealIndexOfWildcardArray) {
  EXPECT_NE(findEvent(EventType::IllegalIndexExpression, "a8", 42, 9), nullptr)
      << "a wildcard index shall be integral";
  EXPECT_NE(findEvent(EventType::RealTypeAsSelect, "r", 42, 12), nullptr) << "r is a real";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsForeachOverWildcardArray) {
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 43, 5), nullptr)
      << "a wildcard-indexed array cannot be used in a foreach loop";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsLocatorMethodsOnWildcardArray) {
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 44, 9), nullptr) << "find_index";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 45, 9), nullptr) << "find";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsIndexMethodOnWildcardArray) {
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 46, 9), nullptr)
      << "the index method is not allowed on a wildcard-indexed array";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsTraversalMethodsOnWildcardArray) {
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 47, 11), nullptr) << "first";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 48, 11), nullptr) << "last";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 49, 11), nullptr) << "next";
  EXPECT_NE(findEvent(EventType::IllegalWildcardIndexUse, "a8", 50, 11), nullptr) << "prev";
}

TEST_F(IllegalAssocIndexTypeTest, ReportsTraversalArgumentOfOtherType) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 51, 20), nullptr)
      << "an int is not assignment compatible with a string index";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
