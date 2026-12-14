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

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class SimpleClassTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleClass.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// 'extern constraint legal2;' appears twice in class A (lines 15 and 17); a class item name
// shall be declared once in the class (IEEE 1800-2023 8.3, 18.5.1).
TEST_F(SimpleClassTest, ConstraintDeclaredTwiceIsReported) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedConstraint, "legal2"), nullptr);
}

// Class A has no member named len, so each use of it in constraint legal is undefined
// (IEEE 1800-2023 18.5, 23.9).
TEST_F(SimpleClassTest, UndeclaredConstraintOperandIsReported) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "len", 10, 9), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "len", 11, 9), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "len", 12, 27), nullptr);
}
TEST_F(SimpleClassTest, ProgramReportsObsoleteUsage) {
  // HLC reports a warning on every program declaration (CompProgramObsoleteUsage). It is a tool message,
  // not an IEEE 1800-2023 rule: Clause 24 keeps programs as a current construct.
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, "class_t", 2, 9), nullptr)
      << "CompProgramObsoleteUsage for 'class_t' at 2:9 not found";
}

// IEEE 1800-2023 Sec 18.5.1: an explicit (extern) constraint prototype without a corresponding
// external constraint block is an error; both prototypes of legal2 are reported.
TEST_F(SimpleClassTest, ExternConstraintWithoutBlockIsReported) {
  EXPECT_NE(findEvent(EventType::CompIllegalConstraint, "legal2", 15, 4), nullptr);
  EXPECT_NE(findEvent(EventType::CompIllegalConstraint, "legal2", 17, 4), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
