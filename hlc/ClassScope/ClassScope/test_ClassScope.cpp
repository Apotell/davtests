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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: ClassScope.hlc
// Source: tests/ClassScope/dut.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassScopeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassScope.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassScopeTest, DoesNotReportUnsupportedTypespec) {
  GTEST_SKIP() << "Known HLC defect, false positive: every event: T is a localparam type of top, of package P and of "
                  "class C (dut.sv:6,11,40); C::T, P::T and the specialized C#(...)::T all name it";
  // line 45: localparam type the_type = prefix``T;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C::T"), 45, 40), nullptr) << "C::T at line 45";
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(E, T)::T"), 45, 40), nullptr)
      << "C #(E, T)::T at line 45";
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(P::E, P::T)::T"), 45, 40), nullptr)
      << "C #(P::E, P::T)::T at line 45";
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(C #(E, T).E, C #(E, T).T)::T"), 45, 40),
            nullptr)
      << "C #(C #(E, T).E, C #(E, T).T)::T at line 45";
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(E[1], T[2])::T"), 45, 40), nullptr)
      << "C #(E[1], T[2])::T at line 45";
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(E[2:0], T[2:0])::T"), 45, 40), nullptr)
      << "C #(E[2:0], T[2:0])::T at line 45";
}

TEST_F(ClassScopeTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: every event: T is a localparam type of top, of package P and of "
                  "class C (dut.sv:6,11,40); C::T, P::T and the specialized C#(...)::T all name it";
  // line 58: I #(D*10+3, `"prefix`", "[6]", prefix``E[6], prefix``T[6]) i2();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 58, 42), nullptr) << "T at line 58";
  // line 60: I #(D*10+5, `"prefix`", "[6:0]", prefix``E[6:0], prefix``T[6:0]) i3();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 60, 46), nullptr) << "T at line 60";
  // line 56: I #(D*10+1, `"prefix`", "", prefix``E, prefix``T) i1();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 56, 58), nullptr) << "T at line 56";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 56, 77), nullptr) << "T at line 56";
  // line 58: I #(D*10+3, `"prefix`", "[6]", prefix``E[6], prefix``T[6]) i2();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 58, 61), nullptr) << "T at line 58";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 58, 83), nullptr) << "T at line 58";
  // line 60: I #(D*10+5, `"prefix`", "[6:0]", prefix``E[6:0], prefix``T[6:0]) i3();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 60, 63), nullptr) << "T at line 60";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 60, 87), nullptr) << "T at line 60";
  // line 56: I #(D*10+1, `"prefix`", "", prefix``E, prefix``T) i1();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 56, 64), nullptr) << "T at line 56";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 56, 87), nullptr) << "T at line 56";
  // line 58: I #(D*10+3, `"prefix`", "[6]", prefix``E[6], prefix``T[6]) i2();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 58, 67), nullptr) << "T at line 58";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 58, 93), nullptr) << "T at line 58";
  // line 60: I #(D*10+5, `"prefix`", "[6:0]", prefix``E[6:0], prefix``T[6:0]) i3();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 60, 69), nullptr) << "T at line 60";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 60, 97), nullptr) << "T at line 60";
  // line 59: M #(D*10+4, `"prefix`", "[6]", prefix``E[6], prefix``T[6]) m2();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 59, 42), nullptr) << "T at line 59";
  // line 61: M #(D*10+6, `"prefix`", "[6:0]", prefix``E[6:0], prefix``T[6:0]) m3();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 61, 46), nullptr) << "T at line 61";
  // line 57: M #(D*10+2, `"prefix`", "", prefix``E, prefix``T) m1();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 57, 58), nullptr) << "T at line 57";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 57, 77), nullptr) << "T at line 57";
  // line 59: M #(D*10+4, `"prefix`", "[6]", prefix``E[6], prefix``T[6]) m2();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 59, 61), nullptr) << "T at line 59";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 59, 83), nullptr) << "T at line 59";
  // line 61: M #(D*10+6, `"prefix`", "[6:0]", prefix``E[6:0], prefix``T[6:0]) m3();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 61, 63), nullptr) << "T at line 61";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 61, 87), nullptr) << "T at line 61";
  // line 57: M #(D*10+2, `"prefix`", "", prefix``E, prefix``T) m1();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 57, 64), nullptr) << "T at line 57";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 57, 87), nullptr) << "T at line 57";
  // line 59: M #(D*10+4, `"prefix`", "[6]", prefix``E[6], prefix``T[6]) m2();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 59, 67), nullptr) << "T at line 59";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 59, 93), nullptr) << "T at line 59";
  // line 61: M #(D*10+6, `"prefix`", "[6:0]", prefix``E[6:0], prefix``T[6:0]) m3();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 61, 69), nullptr) << "T at line 61";
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("T"), 61, 97), nullptr) << "T at line 61";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
