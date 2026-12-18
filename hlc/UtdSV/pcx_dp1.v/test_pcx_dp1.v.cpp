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
// Arguments: pcx_dp1.v.hlc
// Source: tests/UtdSV/pcx_dp1.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PcxDp1VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pcx_dp1.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PcxDp1VTest, ReportsUnsupportedTypespec) {
  // line 132: pcx_dp_maca_r mac0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_maca_r"), 132, 4), nullptr)
      << "pcx_dp_maca_r at line 132";
  // line 168: pcx_dp_macb_r mac1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_r"), 168, 4), nullptr)
      << "pcx_dp_macb_r at line 168";
  // line 184: pcx_dp_macb_r mac2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_r"), 184, 4), nullptr)
      << "pcx_dp_macb_r at line 184";
  // line 221: pcx_dp_macc_r mac3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macc_r"), 221, 4), nullptr)
      << "pcx_dp_macc_r at line 221";
  // line 261: pcx_dp_macb_l mac4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 261, 4), nullptr)
      << "pcx_dp_macb_l at line 261";
  // line 277: pcx_dp_macb_l mac5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 277, 4), nullptr)
      << "pcx_dp_macb_l at line 277";
  // line 293: pcx_dp_macb_l mac6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 293, 4), nullptr)
      << "pcx_dp_macb_l at line 293";
  // line 330: pcx_dp_maca_l mac7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_maca_l"), 330, 4), nullptr)
      << "pcx_dp_maca_l at line 330";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
