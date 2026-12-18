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
// Arguments: issue_00582.hlc
// Source: tests/YosysTests/regression/issue_00582/top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00582Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00582.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00582Test, ReportsUnsupportedTypespec) {
  // line 4: SB_LUT4 #(.LUT_INIT(16'h9696)) inst0 (.I0(I0), .I1(I1), .I2(CIN), .I3(1'b0), .O(inst0_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 4, 1), nullptr)
      << "SB_LUT4 at line 4";
  // line 5: SB_CARRY inst1 (.I0(I0), .I1(I1), .CI(CIN), .CO(inst1_CO));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_CARRY"), 5, 1), nullptr)
      << "SB_CARRY at line 5";
  // line 36: SB_DFFE inst0 (.C(CLK), .E(CE), .D(I[0]), .Q(inst0_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 36, 1), nullptr)
      << "SB_DFFE at line 36";
  // line 37: SB_DFFE inst1 (.C(CLK), .E(CE), .D(I[1]), .Q(inst1_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 37, 1), nullptr)
      << "SB_DFFE at line 37";
  // line 38: SB_DFFE inst2 (.C(CLK), .E(CE), .D(I[2]), .Q(inst2_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 38, 1), nullptr)
      << "SB_DFFE at line 38";
  // line 39: SB_DFFE inst3 (.C(CLK), .E(CE), .D(I[3]), .Q(inst3_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 39, 1), nullptr)
      << "SB_DFFE at line 39";
  // line 40: SB_DFFE inst4 (.C(CLK), .E(CE), .D(I[4]), .Q(inst4_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 40, 1), nullptr)
      << "SB_DFFE at line 40";
  // line 56: SB_LUT4 #(.LUT_INIT(16'hCACA)) inst0 (.I0(I[0]), .I1(I[1]), .I2(S), .I3(1'b0), .O(inst0_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 56, 1), nullptr)
      << "SB_LUT4 at line 56";
  // line 117: SB_DFFSR inst0 (.C(CLK), .R(RESET), .D(I[0]), .Q(inst0_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 117, 1), nullptr)
      << "SB_DFFSR at line 117";
  // line 118: SB_DFFSR inst1 (.C(CLK), .R(RESET), .D(I[1]), .Q(inst1_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 118, 1), nullptr)
      << "SB_DFFSR at line 118";
  // line 119: SB_DFFSR inst2 (.C(CLK), .R(RESET), .D(I[2]), .Q(inst2_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 119, 1), nullptr)
      << "SB_DFFSR at line 119";
  // line 120: SB_DFFSR inst3 (.C(CLK), .R(RESET), .D(I[3]), .Q(inst3_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 120, 1), nullptr)
      << "SB_DFFSR at line 120";
  // line 121: SB_DFFSR inst4 (.C(CLK), .R(RESET), .D(I[4]), .Q(inst4_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 121, 1), nullptr)
      << "SB_DFFSR at line 121";
  // line 122: SB_DFFSR inst5 (.C(CLK), .R(RESET), .D(I[5]), .Q(inst5_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 122, 1), nullptr)
      << "SB_DFFSR at line 122";
  // line 123: SB_DFFSR inst6 (.C(CLK), .R(RESET), .D(I[6]), .Q(inst6_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 123, 1), nullptr)
      << "SB_DFFSR at line 123";
  // line 124: SB_DFFSR inst7 (.C(CLK), .R(RESET), .D(I[7]), .Q(inst7_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFSR"), 124, 1), nullptr)
      << "SB_DFFSR at line 124";
  // line 145: SB_LUT4 #(.LUT_INIT(16'h8282)) inst0 (.I0(1'b1), .I1(I0[0]), .I2(I1[0]), .I3(1'b0), .O(inst0_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 145, 1), nullptr)
      << "SB_LUT4 at line 145";
  // line 146: SB_LUT4 #(.LUT_INIT(16'h8282)) inst1 (.I0(inst0_O), .I1(I0[1]), .I2(I1[1]), .I3(1'b0), .O(inst1_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 146, 1), nullptr)
      << "SB_LUT4 at line 146";
  // line 147: SB_LUT4 #(.LUT_INIT(16'h8282)) inst2 (.I0(inst1_O), .I1(I0[2]), .I2(I1[2]), .I3(1'b0), .O(inst2_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 147, 1), nullptr)
      << "SB_LUT4 at line 147";
  // line 148: SB_LUT4 #(.LUT_INIT(16'h8282)) inst3 (.I0(inst2_O), .I1(I0[3]), .I2(I1[3]), .I3(1'b0), .O(inst3_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 148, 1), nullptr)
      << "SB_LUT4 at line 148";
  // line 149: SB_LUT4 #(.LUT_INIT(16'h8282)) inst4 (.I0(inst3_O), .I1(I0[4]), .I2(I1[4]), .I3(1'b0), .O(inst4_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 149, 1), nullptr)
      << "SB_LUT4 at line 149";
  // line 150: SB_LUT4 #(.LUT_INIT(16'h8282)) inst5 (.I0(inst4_O), .I1(I0[5]), .I2(I1[5]), .I3(1'b0), .O(inst5_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 150, 1), nullptr)
      << "SB_LUT4 at line 150";
  // line 151: SB_LUT4 #(.LUT_INIT(16'h8282)) inst6 (.I0(inst5_O), .I1(I0[6]), .I2(I1[6]), .I3(1'b0), .O(inst6_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 151, 1), nullptr)
      << "SB_LUT4 at line 151";
  // line 152: SB_LUT4 #(.LUT_INIT(16'h8282)) inst7 (.I0(inst6_O), .I1(I0[7]), .I2(I1[7]), .I3(1'b0), .O(inst7_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 152, 1), nullptr)
      << "SB_LUT4 at line 152";
  // line 193: SB_DFFE inst0 (.C(CLK), .E(CE), .D(I[0]), .Q(inst0_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 193, 1), nullptr)
      << "SB_DFFE at line 193";
  // line 194: SB_DFFE inst1 (.C(CLK), .E(CE), .D(I[1]), .Q(inst1_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 194, 1), nullptr)
      << "SB_DFFE at line 194";
  // line 195: SB_DFFE inst2 (.C(CLK), .E(CE), .D(I[2]), .Q(inst2_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 195, 1), nullptr)
      << "SB_DFFE at line 195";
  // line 196: SB_DFFE inst3 (.C(CLK), .E(CE), .D(I[3]), .Q(inst3_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 196, 1), nullptr)
      << "SB_DFFE at line 196";
  // line 219: SB_DFFE inst0 (.C(CLK), .E(CE), .D(I[0]), .Q(inst0_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 219, 1), nullptr)
      << "SB_DFFE at line 219";
  // line 220: SB_DFFE inst1 (.C(CLK), .E(CE), .D(I[1]), .Q(inst1_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 220, 1), nullptr)
      << "SB_DFFE at line 220";
  // line 221: SB_DFFE inst2 (.C(CLK), .E(CE), .D(I[2]), .Q(inst2_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 221, 1), nullptr)
      << "SB_DFFE at line 221";
  // line 222: SB_DFFE inst3 (.C(CLK), .E(CE), .D(I[3]), .Q(inst3_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 222, 1), nullptr)
      << "SB_DFFE at line 222";
  // line 223: SB_DFFE inst4 (.C(CLK), .E(CE), .D(I[4]), .Q(inst4_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 223, 1), nullptr)
      << "SB_DFFE at line 223";
  // line 224: SB_DFFE inst5 (.C(CLK), .E(CE), .D(I[5]), .Q(inst5_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 224, 1), nullptr)
      << "SB_DFFE at line 224";
  // line 225: SB_DFFE inst6 (.C(CLK), .E(CE), .D(I[6]), .Q(inst6_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 225, 1), nullptr)
      << "SB_DFFE at line 225";
  // line 226: SB_DFFE inst7 (.C(CLK), .E(CE), .D(I[7]), .Q(inst7_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 226, 1), nullptr)
      << "SB_DFFE at line 226";
  // line 254: SB_LUT4 #(.LUT_INIT(16'hEEEE)) inst0 (.I0(I[0]), .I1(I[1]), .I2(1'b0), .I3(1'b0), .O(inst0_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 254, 1), nullptr)
      << "SB_LUT4 at line 254";
  // line 260: SB_LUT4 #(.LUT_INIT(16'h8888)) inst0 (.I0(I[0]), .I1(I[1]), .I2(1'b0), .I3(1'b0), .O(inst0_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 260, 1), nullptr)
      << "SB_LUT4 at line 260";
  // line 374: SB_DFFE inst0 (.C(CLK), .E(CE), .D(I[0]), .Q(inst0_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 374, 1), nullptr)
      << "SB_DFFE at line 374";
  // line 375: SB_DFFE inst1 (.C(CLK), .E(CE), .D(I[1]), .Q(inst1_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 375, 1), nullptr)
      << "SB_DFFE at line 375";
  // line 376: SB_DFFE inst2 (.C(CLK), .E(CE), .D(I[2]), .Q(inst2_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 376, 1), nullptr)
      << "SB_DFFE at line 376";
  // line 377: SB_DFFE inst3 (.C(CLK), .E(CE), .D(I[3]), .Q(inst3_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 377, 1), nullptr)
      << "SB_DFFE at line 377";
  // line 378: SB_DFFE inst4 (.C(CLK), .E(CE), .D(I[4]), .Q(inst4_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 378, 1), nullptr)
      << "SB_DFFE at line 378";
  // line 379: SB_DFFE inst5 (.C(CLK), .E(CE), .D(I[5]), .Q(inst5_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 379, 1), nullptr)
      << "SB_DFFE at line 379";
  // line 380: SB_DFFE inst6 (.C(CLK), .E(CE), .D(I[6]), .Q(inst6_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 380, 1), nullptr)
      << "SB_DFFE at line 380";
  // line 381: SB_DFFE inst7 (.C(CLK), .E(CE), .D(I[7]), .Q(inst7_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 381, 1), nullptr)
      << "SB_DFFE at line 381";
  // line 382: SB_DFFE inst8 (.C(CLK), .E(CE), .D(I[8]), .Q(inst8_Q));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_DFFE"), 382, 1), nullptr)
      << "SB_DFFE at line 382";
  // line 499: SB_LUT4 #(.LUT_INIT(16'h0001)) inst34 (.I0(inst33_O[0]), .I1(inst33_O[1]), .I2(inst33_O[2]),
  // .I3(inst33_O[3]), .O(inst34_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 499, 1), nullptr)
      << "SB_LUT4 at line 499";
  // line 500: SB_LUT4 #(.LUT_INIT(16'h0100)) inst35 (.I0(inst33_O[0]), .I1(inst33_O[1]), .I2(inst33_O[2]),
  // .I3(inst33_O[3]), .O(inst35_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 500, 1), nullptr)
      << "SB_LUT4 at line 500";
  // line 514: STEN inst49
  // (.I({{{inst48_O[7],inst48_O[6],inst48_O[5],inst48_O[4],inst48_O[3],inst48_O[2],inst48_O[1],inst48_O[0]}}}),
  // .O(inst49_O));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("STEN"), 514, 1), nullptr) << "STEN at line 514";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
