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

class UnitClassTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitClass.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// F001 and F00 are each declared more than once in the same scope (lines 7-8 and 15-16); a name
// shall be declared once in a scope (IEEE 1800-2023 3.13, 6.20).
TEST_F(UnitClassTest, ParameterDeclaredTwiceIsReported) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedParameter, "F001"), nullptr);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedParameter, "F00"), nullptr);
}

// A name shall be declared once in a scope (IEEE 1800-2023 3.13): typedef ClosedCurve, inner
// class B and covergroup memory are each declared twice.
TEST_F(UnitClassTest, OtherItemsDeclaredTwiceAreReported) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTypedef, "ClosedCurve", 12, 2), nullptr);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedInnerClass, "B", 19, 4), nullptr);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedCovergroup, "memory", 35, 1), nullptr);
}

TEST_F(UnitClassTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("DD"), 24, 4), nullptr) << "DD at top.v:24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
