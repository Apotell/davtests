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
// Arguments: synth_greenpak4_wide_ffs.hlc
// Source: tests/YosysTests/architecture/synth_greenpak4_wide_ffs/top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SynthGreenpak4WideFfsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "synth_greenpak4_wide_ffs.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SynthGreenpak4WideFfsTest, ReportsUnsupportedTypespec) {
  // line 22: GP_DFF u_gp_dffr (d,clk,nq);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_DFF"), 22, 5), nullptr)
      << "GP_DFF at line 22";
  // line 24: GP_INV u_gp_inv (nq,q);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_INV"), 24, 5), nullptr)
      << "GP_INV at line 24";
  // line 33: GP_DFFR u_gp_dffr (d,clk,clr,nq);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_DFFR"), 33, 5), nullptr)
      << "GP_DFFR at line 33";
  // line 35: GP_INV u_gp_inv (nq,q);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_INV"), 35, 5), nullptr)
      << "GP_INV at line 35";
  // line 44: GP_DFFS u_gp_dffs (d,clk,clr,nq);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_DFFS"), 44, 5), nullptr)
      << "GP_DFFS at line 44";
  // line 46: GP_INV u_gp_inv (nq,q);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_INV"), 46, 5), nullptr)
      << "GP_INV at line 46";
  // line 55: GP_DFFSI u_gp_dffs (d,clk,clr,nq);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_DFFSI"), 55, 5), nullptr)
      << "GP_DFFSI at line 55";
  // line 57: GP_INV u_gp_inv (nq,q);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_INV"), 57, 5), nullptr)
      << "GP_INV at line 57";
  // line 66: GP_DLATCHS u_gp_dffs (d,clk,clr,nq);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_DLATCHS"), 66, 5), nullptr)
      << "GP_DLATCHS at line 66";
  // line 68: GP_INV u_gp_inv (nq,q);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_INV"), 68, 5), nullptr)
      << "GP_INV at line 68";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
