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
// Arguments: t_case_huge.hlc
// Source: tests/Verilator/t_case_huge.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TCaseHugeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_case_huge.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TCaseHugeTest, ReportsUnsupportedTypespec) {
  // line 54: t_case_huge_sub2 sub2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub2"), 54, 4), nullptr)
      << "t_case_huge_sub2 at line 54";
  // line 61: t_case_huge_sub3 sub3 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub3"), 61, 4), nullptr)
      << "t_case_huge_sub3 at line 61";
  // line 75: t_case_huge_sub s0 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 75, 4), nullptr)
      << "t_case_huge_sub at line 75";
  // line 82: t_case_huge_sub s1 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 82, 4), nullptr)
      << "t_case_huge_sub at line 82";
  // line 89: t_case_huge_sub s2 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 89, 4), nullptr)
      << "t_case_huge_sub at line 89";
  // line 96: t_case_huge_sub s3 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 96, 4), nullptr)
      << "t_case_huge_sub at line 96";
  // line 103: t_case_huge_sub s4 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 103, 4), nullptr)
      << "t_case_huge_sub at line 103";
  // line 110: t_case_huge_sub s5 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 110, 4), nullptr)
      << "t_case_huge_sub at line 110";
  // line 117: t_case_huge_sub s6 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 117, 4), nullptr)
      << "t_case_huge_sub at line 117";
  // line 124: t_case_huge_sub s7 (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub"), 124, 4), nullptr)
      << "t_case_huge_sub at line 124";
  // line 132: t_case_huge_sub4 q (/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_case_huge_sub4"), 132, 4), nullptr)
      << "t_case_huge_sub4 at line 132";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
