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
// Arguments: issue_00160.hlc
// Source: tests/YosysTests/regression/issue_00160/top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00160Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00160.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00160Test, ReportsUnsupportedTypespec) {
  // line 6: SB_LUT4 #(.LUT_INIT(16'hC33C)) inst0 (.I0(1'b0), .I1(I0[0]), .I2(I1[0]), .I3(1'b0), .O(inst0_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 6, 1), nullptr)
      << "SB_LUT4 at line 6";
  // line 7: SB_CARRY inst1 (.I0(I0[0]), .I1(I1[0]), .CI(1'b0), .CO(inst1_CO));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_CARRY"), 7, 1), nullptr)
      << "SB_CARRY at line 7";
  // line 8: SB_LUT4 #(.LUT_INIT(16'hC33C)) inst2 (.I0(1'b0), .I1(I0[1]), .I2(I1[1]), .I3(inst1_CO), .O(inst2_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 8, 1), nullptr)
      << "SB_LUT4 at line 8";
  // line 9: SB_CARRY inst3 (.I0(I0[1]), .I1(I1[1]), .CI(inst1_CO), .CO(inst3_CO));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_CARRY"), 9, 1), nullptr)
      << "SB_CARRY at line 9";
  // line 18: SB_DFFE inst0 (.C(CLK), .E(CE), .D(I[0]), .Q(inst0_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 18, 1), nullptr)
      << "SB_DFFE at line 18";
  // line 19: SB_DFFE inst1 (.C(CLK), .E(CE), .D(I[1]), .Q(inst1_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 19, 1), nullptr)
      << "SB_DFFE at line 19";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
