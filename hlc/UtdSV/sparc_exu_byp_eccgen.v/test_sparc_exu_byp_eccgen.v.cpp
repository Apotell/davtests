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
// Arguments: sparc_exu_byp_eccgen.v.hlc
// Source: tests/UtdSV/sparc_exu_byp_eccgen.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SparcExuBypEccgenVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sparc_exu_byp_eccgen.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SparcExuBypEccgenVTest, ReportsUnsupportedTypespec) {
  // line 54: dff_s Imsk_5_ ( .q(msk_w5), .din(msk[5]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 54, 3), nullptr) << "dff_s at line 54";
  // line 55: dff_s Imsk_4_ ( .q(msk_w4), .din(msk[4]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 55, 3), nullptr) << "dff_s at line 55";
  // line 56: dff_s Ip0ff_7_ ( .q(p0_w[7]), .din(p0_g[7]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 56, 3), nullptr) << "dff_s at line 56";
  // line 57: dff_s Ip0ff_6_ ( .q(p0_w[6]), .din(p0_g[6]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 57, 3), nullptr) << "dff_s at line 57";
  // line 58: dff_s Ip0ff_5_ ( .q(p0_w[5]), .din(p0_g[5]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 58, 3), nullptr) << "dff_s at line 58";
  // line 59: dff_s Ip0ff_4_ ( .q(p0_w[4]), .din(p0_g[4]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 59, 3), nullptr) << "dff_s at line 59";
  // line 60: dff_s Ip0ff_3_ ( .q(p0_w[3]), .din(p0_g[3]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 60, 3), nullptr) << "dff_s at line 60";
  // line 61: dff_s Ip0ff_2_ ( .q(p0_w[2]), .din(p0_g[2]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 61, 3), nullptr) << "dff_s at line 61";
  // line 62: dff_s Ip0ff_1_ ( .q(p0_w[1]), .din(p0_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 62, 3), nullptr) << "dff_s at line 62";
  // line 63: dff_s Ip0ff_0_ ( .q(p0_w[0]), .din(p0_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 63, 3), nullptr) << "dff_s at line 63";
  // line 64: dff_s Ip1ff_7_ ( .q(p1_w[7]), .din(p1_g[7]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 64, 3), nullptr) << "dff_s at line 64";
  // line 65: dff_s Ip1ff_6_ ( .q(p1_w[6]), .din(p1_g[6]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 65, 3), nullptr) << "dff_s at line 65";
  // line 66: dff_s Ip1ff_5_ ( .q(p1_w[5]), .din(p1_g[5]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 66, 3), nullptr) << "dff_s at line 66";
  // line 67: dff_s Ip1ff_4_ ( .q(p1_w[4]), .din(p1_g[4]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 67, 3), nullptr) << "dff_s at line 67";
  // line 68: dff_s Ip1ff_3_ ( .q(p1_w[3]), .din(p1_g[3]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 68, 3), nullptr) << "dff_s at line 68";
  // line 69: dff_s Ip1ff_2_ ( .q(p1_w[2]), .din(p1_g[2]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 69, 3), nullptr) << "dff_s at line 69";
  // line 70: dff_s Ip1ff_1_ ( .q(p1_w[1]), .din(p1_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 70, 3), nullptr) << "dff_s at line 70";
  // line 71: dff_s Ip1ff_0_ ( .q(p1_w[0]), .din(p1_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 71, 3), nullptr) << "dff_s at line 71";
  // line 72: dff_s Ip2ff_7_ ( .q(p2_w[7]), .din(p2_g[7]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 72, 3), nullptr) << "dff_s at line 72";
  // line 73: dff_s Ip2ff_6_ ( .q(p2_w[6]), .din(p2_g[6]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 73, 3), nullptr) << "dff_s at line 73";
  // line 74: dff_s Ip2ff_5_ ( .q(p2_w[5]), .din(p2_g[5]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 74, 3), nullptr) << "dff_s at line 74";
  // line 75: dff_s Ip2ff_4_ ( .q(p2_w[4]), .din(p2_g[4]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 75, 3), nullptr) << "dff_s at line 75";
  // line 76: dff_s Ip2ff_3_ ( .q(p2_w[3]), .din(p2_g[3]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 76, 3), nullptr) << "dff_s at line 76";
  // line 77: dff_s Ip2ff_2_ ( .q(p2_w[2]), .din(p2_g[2]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 77, 3), nullptr) << "dff_s at line 77";
  // line 78: dff_s Ip2ff_1_ ( .q(p2_w[1]), .din(p2_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 78, 3), nullptr) << "dff_s at line 78";
  // line 79: dff_s Ip2ff_0_ ( .q(p2_w[0]), .din(p2_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 79, 3), nullptr) << "dff_s at line 79";
  // line 80: dff_s Ip3ff_7_ ( .q(p3_w[7]), .din(p3_g[7]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 80, 3), nullptr) << "dff_s at line 80";
  // line 81: dff_s Ip3ff_6_ ( .q(p3_w[6]), .din(p3_g[6]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 81, 3), nullptr) << "dff_s at line 81";
  // line 82: dff_s Ip3ff_5_ ( .q(p3_w[5]), .din(p3_g[5]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 82, 3), nullptr) << "dff_s at line 82";
  // line 83: dff_s Ip3ff_4_ ( .q(p3_w[4]), .din(p3_g[4]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 83, 3), nullptr) << "dff_s at line 83";
  // line 84: dff_s Ip3ff_3_ ( .q(p3_w[3]), .din(p3_g[3]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 84, 3), nullptr) << "dff_s at line 84";
  // line 85: dff_s Ip3ff_2_ ( .q(p3_w[2]), .din(p3_g[2]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 85, 3), nullptr) << "dff_s at line 85";
  // line 86: dff_s Ip3ff_1_ ( .q(p3_w[1]), .din(p3_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 86, 3), nullptr) << "dff_s at line 86";
  // line 87: dff_s Ip3ff_0_ ( .q(p3_w[0]), .din(p3_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 87, 3), nullptr) << "dff_s at line 87";
  // line 88: dff_s Ip4ff_3_ ( .q(p4_w[3]), .din(p4_g[3]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 88, 3), nullptr) << "dff_s at line 88";
  // line 89: dff_s Ip4ff_2_ ( .q(p4_w[2]), .din(p4_g[2]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 89, 3), nullptr) << "dff_s at line 89";
  // line 90: dff_s Ip4ff_1_ ( .q(p4_w[1]), .din(p4_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 90, 3), nullptr) << "dff_s at line 90";
  // line 91: dff_s Ip4ff_0_ ( .q(p4_w[0]), .din(p4_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 91, 3), nullptr) << "dff_s at line 91";
  // line 92: dff_s Ip5ff_1_ ( .q(p5_w[1]), .din(p5_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 92, 3), nullptr) << "dff_s at line 92";
  // line 93: dff_s Ip5ff_0_ ( .q(p5_w[0]), .din(p5_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 93, 3), nullptr) << "dff_s at line 93";
  // line 94: dff_s Ip6ff_1_ ( .q(p6_w[1]), .din(p6_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 94, 3), nullptr) << "dff_s at line 94";
  // line 95: dff_s Ip6ff_0_ ( .q(p6_w[0]), .din(p6_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 95, 3), nullptr) << "dff_s at line 95";
  // line 96: dff_s Ip7ff_7_ ( .q(p7_w[7]), .din(p7_g[7]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 96, 3), nullptr) << "dff_s at line 96";
  // line 97: dff_s Ip7ff_6_ ( .q(p7_w[6]), .din(p7_g[6]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 97, 3), nullptr) << "dff_s at line 97";
  // line 98: dff_s Ip7ff_5_ ( .q(p7_w[5]), .din(p7_g[5]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 98, 3), nullptr) << "dff_s at line 98";
  // line 99: dff_s Ip7ff_4_ ( .q(p7_w[4]), .din(p7_g[4]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 99, 3), nullptr) << "dff_s at line 99";
  // line 100: dff_s Ip7ff_3_ ( .q(p7_w[3]), .din(p7_g[3]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 100, 3), nullptr)
      << "dff_s at line 100";
  // line 101: dff_s Ip7ff_2_ ( .q(p7_w[2]), .din(p7_g[2]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 101, 3), nullptr)
      << "dff_s at line 101";
  // line 102: dff_s Ip7ff_1_ ( .q(p7_w[1]), .din(p7_g[1]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 102, 3), nullptr)
      << "dff_s at line 102";
  // line 103: dff_s Ip7ff_0_ ( .q(p7_w[0]), .din(p7_g[0]), .clk(clk), .se(se), .si(), .so());
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 103, 3), nullptr)
      << "dff_s at line 103";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
