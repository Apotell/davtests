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
// Arguments: t_trace_complex.hlc
// Source: tests/Verilator/t_trace_complex.v
//
// CompIncompatibleTypes: an integral value shall not be assigned to an enum variable without a cast
// (Sec 6.19.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TTraceComplexTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_trace_complex.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TTraceComplexTest, ReportsCompIncompatibleTypes) {
  // line 80: v_enumed <= v_enumed + 1;
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, std::string_view("v_enumed"), 80, 7), nullptr)
      << "v_enumed at line 80";
  // line 81: v_enumed2 <= v_enumed2 + 2;
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, std::string_view("v_enumed2"), 81, 7), nullptr)
      << "v_enumed2 at line 81";
  // line 82: v_enumb <= v_enumb - 1;
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, std::string_view("v_enumb"), 82, 7), nullptr)
      << "v_enumb at line 82";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
