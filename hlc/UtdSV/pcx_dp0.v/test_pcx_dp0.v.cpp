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
// Arguments: pcx_dp0.v.hlc
// Source: tests/UtdSV/pcx_dp0.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PcxDp0VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pcx_dp0.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PcxDp0VTest, ReportsUnsupportedTypespec) {
  // line 136: pcx_dp_maca_r mac0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_maca_r"), 136, 4), nullptr)
      << "pcx_dp_maca_r at line 136";
  // line 172: pcx_dp_macb_r mac1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_r"), 172, 4), nullptr)
      << "pcx_dp_macb_r at line 172";
  // line 188: pcx_dp_macb_r mac2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_r"), 188, 4), nullptr)
      << "pcx_dp_macb_r at line 188";
  // line 226: pcx_dp_macc_r mac3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macc_r"), 226, 4), nullptr)
      << "pcx_dp_macc_r at line 226";
  // line 265: pcx_dp_macb_l mac4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 265, 4), nullptr)
      << "pcx_dp_macb_l at line 265";
  // line 281: pcx_dp_macb_l mac5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 281, 4), nullptr)
      << "pcx_dp_macb_l at line 281";
  // line 297: pcx_dp_macb_l mac6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_macb_l"), 297, 4), nullptr)
      << "pcx_dp_macb_l at line 297";
  // line 334: pcx_dp_maca_l mac7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_maca_l"), 334, 4), nullptr)
      << "pcx_dp_maca_l at line 334";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
