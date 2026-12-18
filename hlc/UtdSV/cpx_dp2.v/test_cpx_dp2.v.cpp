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
// Arguments: cpx_dp2.v.hlc
// Source: tests/UtdSV/cpx_dp2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CpxDp2VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cpx_dp2.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CpxDp2VTest, ReportsUnsupportedTypespec) {
  // line 152: cpx_dp_maca_r mac0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_maca_r"), 152, 4), nullptr)
      << "cpx_dp_maca_r at line 152";
  // line 190: cpx_dp_macc_r mac1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macc_r"), 190, 4), nullptr)
      << "cpx_dp_macc_r at line 190";
  // line 229: cpx_dp_macb_l mac3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macb_l"), 229, 4), nullptr)
      << "cpx_dp_macb_l at line 229";
  // line 267: cpx_dp_macb_l mac4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macb_l"), 267, 4), nullptr)
      << "cpx_dp_macb_l at line 267";
  // line 305: cpx_dp_macb_l mac6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macb_l"), 305, 4), nullptr)
      << "cpx_dp_macb_l at line 305";
  // line 342: cpx_dp_maca_l mac7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_maca_l"), 342, 4), nullptr)
      << "cpx_dp_maca_l at line 342";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
