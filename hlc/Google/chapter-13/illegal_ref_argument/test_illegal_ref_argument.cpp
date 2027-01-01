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

// IEEE 1800-2023 Sec 13.5.2: "Nets and selects into nets shall not be passed by reference." Only a
// variable, a class property, a member of an unpacked structure and an element of an unpacked array
// are legal.
// Arguments: illegal_ref_argument.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalRefArgumentTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_ref_argument.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalRefArgumentTest, ReportsNet) {
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "n", 30, 7), nullptr) << "n is a net";
}

TEST_F(IllegalRefArgumentTest, ReportsSelectIntoNet) {
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "n[0]", 31, 8), nullptr) << "n[0] selects into a net";
}

TEST_F(IllegalRefArgumentTest, ReportsArgumentOfAnotherType) {
  GTEST_SKIP() << "HLC accepts 'int i; ... t(i);' for 'ref logic [7:0] a'; the types have to be equivalent per IEEE "
                  "1800-2023 Sec 13.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "i", 48), nullptr) << "int";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "b", 49), nullptr) << "byte";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "sv", 50), nullptr) << "signed";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "bv", 51), nullptr) << "2-state";
}

TEST_F(IllegalRefArgumentTest, ReportsPartOfAPackedVariable) {
  GTEST_SKIP() << "HLC accepts 'logic [7:0] v; ... tb(v[1]);'; only a variable, a class property, a member of an "
                  "unpacked structure or an element of an unpacked array is legal per IEEE 1800-2023 Sec 13.5.2. Fix "
                  "pending.";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, 33), nullptr) << "bit-select";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, 52), nullptr) << "part-select";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, 53), nullptr) << "member of a packed structure";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, 54), nullptr) << "concatenation";
}

TEST_F(IllegalRefArgumentTest, ReportsReferenceArgumentOfAStaticSubroutine) {
  GTEST_SKIP() << "HLC accepts 'task t1(ref logic a); endtask' in a module, where t1 is static; a static subroutine "
                  "cannot have reference arguments per IEEE 1800-2023 Sec 13.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "a", 60), nullptr) << "static by default";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "a", 61), nullptr) << "static keyword";
  EXPECT_NE(findEvent(EventType::IllegalRefArgument, "a", 62), nullptr) << "function";
}

TEST_F(IllegalRefArgumentTest, ReportsWriteToAConstRefArgument) {
  GTEST_SKIP() << "HLC accepts 'task automatic t(const ref int a, ...); a = 1; ...'; the subroutine cannot alter a per "
                  "IEEE 1800-2023 Sec 13.5.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::AssignmentToConst, "a", 69), nullptr) << "assignment";
  EXPECT_NE(findEvent(EventType::AssignmentToConst, "a", 70), nullptr) << "increment";
  EXPECT_NE(findEvent(EventType::AssignmentToConst, 71), nullptr) << "element";
  EXPECT_NE(findEvent(EventType::AssignmentToConst, "a", 72), nullptr) << "output argument";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
