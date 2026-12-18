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
// Arguments: t_vlt_warn.hlc
// Source: tests/Verilator/t_vlt_warn.v
//
// CompAssignmentTruncation: the right-hand side has more significant bits than the target; the most
// significant bits are truncated (Sec 10.7).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVltWarnTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_vlt_warn.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVltWarnTest, ReportsCompAssignmentTruncation) {
  // line 18: reg width_warn_var_line18 = 2'b11; // Width warning - must be line 18
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("width_warn_var_line18"), 18, 32), nullptr)
      << "width_warn_var_line18 at line 18";
  // line 19: reg width_warn2_var_line19 = 2'b11; // Width warning - must be line 19
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("width_warn2_var_line19"), 19, 33), nullptr)
      << "width_warn2_var_line19 at line 19";
  // line 20: reg width_warn3_var_line20 = 2'b11; // Width warning - must be line 20
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("width_warn3_var_line20"), 20, 33), nullptr)
      << "width_warn3_var_line20 at line 20";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
