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
// Arguments: pcx_dp4.v.hlc
// Source: tests/UtdSV/pcx_dp4.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PcxDp4VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pcx_dp4.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PcxDp4VTest, ReportsUnsupportedTypespec) {
  // line 135: pcx_dp_maca_r mac0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_maca_r"), 135, 4), nullptr)
      << "pcx_dp_maca_r at line 135";
  // line 171: pcx_dp_macb_r mac1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_r"), 171, 4), nullptr)
      << "pcx_dp_macb_r at line 171";
  // line 187: pcx_dp_macb_r mac2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_r"), 187, 4), nullptr)
      << "pcx_dp_macb_r at line 187";
  // line 203: pcx_dp_macb_r mac3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_r"), 203, 4), nullptr)
      << "pcx_dp_macb_r at line 203";
  // line 241: pcx_dp_macc_l mac4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macc_l"), 241, 4), nullptr)
      << "pcx_dp_macc_l at line 241";
  // line 280: pcx_dp_macb_l mac5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 280, 4), nullptr)
      << "pcx_dp_macb_l at line 280";
  // line 296: pcx_dp_macb_l mac6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 296, 4), nullptr)
      << "pcx_dp_macb_l at line 296";
  // line 333: pcx_dp_maca_l mac7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_maca_l"), 333, 4), nullptr)
      << "pcx_dp_maca_l at line 333";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
