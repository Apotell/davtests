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

// IEEE 1800-2023 Sec 7.5.1: new[] "sets the size of a dynamic array". Applying it to a fixed-size
// array, a queue, an associative array or a scalar is illegal; dyn = new[4] and dyn = new[8](dyn)
// are legal; the initializer of new[] shall be assignment compatible with the target. Sec 7.6: a
// fixed-size target needs as many elements as the source, and a packed array cannot be assigned to an
// unpacked array without a cast. Sec 7.7: the four fun() calls are the illegal examples of the
// standard. Sec 7.9.9, 7.9.10: associative arrays are assigned and passed only to associative arrays
// with the same index type.
// Arguments: illegal_new_target.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalNewTargetTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_new_target.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalNewTargetTest, ReportsFixedSizeArray) {
  EXPECT_NE(findEvent(EventType::IllegalNewTarget, "fixed", 28, 5), nullptr)
      << "fixed is a fixed-size array";
}

TEST_F(IllegalNewTargetTest, ReportsQueue) {
  EXPECT_NE(findEvent(EventType::IllegalNewTarget, "q", 29, 5), nullptr) << "q is a queue";
}

TEST_F(IllegalNewTargetTest, ReportsAssociativeArray) {
  EXPECT_NE(findEvent(EventType::IllegalNewTarget, "assoc", 30, 5), nullptr)
      << "assoc is an associative array";
}

TEST_F(IllegalNewTargetTest, ReportsScalar) {
  EXPECT_NE(findEvent(EventType::IllegalNewTarget, "scalar", 31, 5), nullptr) << "scalar is an int";
}

TEST_F(IllegalNewTargetTest, ReportsIncompatibleNewInitializer) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 47, 18), nullptr) << "string elements for an int array";
}

TEST_F(IllegalNewTargetTest, ReportsFixedSizeArraysOfDifferentSizes) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 48, 9), nullptr) << "10 and 8 elements";
}

TEST_F(IllegalNewTargetTest, ReportsPackedArrayAssignedToUnpackedArray) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 49, 10), nullptr) << "pk is packed, up unpacked";
}

TEST_F(IllegalNewTargetTest, ReportsAssociativeArrayAssignedToOrFromOtherArrays) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 50, 9), nullptr) << "associative to fixed-size";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 51, 10), nullptr) << "dynamic to associative";
}

TEST_F(IllegalNewTargetTest, ReportsIncompatibleArrayArguments) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 52, 9), nullptr) << "logic elements";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 53, 9), nullptr) << "event elements";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 54, 9), nullptr) << "one dimension";
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 55, 9), nullptr) << "size 4 instead of 3";
}

TEST_F(IllegalNewTargetTest, ReportsAssociativeArgumentWithOtherIndexType) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 56, 9), nullptr) << "string index for an int index";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
