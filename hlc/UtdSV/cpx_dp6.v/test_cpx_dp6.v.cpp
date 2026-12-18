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
// Arguments: cpx_dp6.v.hlc
// Source: tests/UtdSV/cpx_dp6.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CpxDp6VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cpx_dp6.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CpxDp6VTest, ReportsUnsupportedTypespec) {
  // line 150: cpx_dp_maca_r mac0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_maca_r"), 150, 4), nullptr)
      << "cpx_dp_maca_r at line 150";
  // line 187: cpx_dp_macb_r mac1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macb_r"), 187, 4), nullptr)
      << "cpx_dp_macb_r at line 187";
  // line 225: cpx_dp_macb_r mac3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macb_r"), 225, 4), nullptr)
      << "cpx_dp_macb_r at line 225";
  // line 263: cpx_dp_macb_r mac4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macb_r"), 263, 4), nullptr)
      << "cpx_dp_macb_r at line 263";
  // line 301: cpx_dp_macb_r mac6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macb_r"), 301, 4), nullptr)
      << "cpx_dp_macb_r at line 301";
  // line 341: cpx_dp_macc_l mac7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_macc_l"), 341, 4), nullptr)
      << "cpx_dp_macc_l at line 341";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
