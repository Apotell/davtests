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
// Arguments: fpu_div.v.hlc
// Source: tests/UtdSV/fpu_div.v
//
// CompUndeclaredPort: each port named in a non-ANSI port list shall also be declared in the module body
// as input, output, inout, ref or an interface port (Sec 23.2.2.1).
// CompPortDeclarationNotInPortList: in a module with a non-ANSI list of ports, a port declaration in the
// body gives the direction of a port of that list (Sec 23.2.2.1); the declared name is not in the list.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuDivVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_div.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuDivVTest, ReportsCompUndeclaredPort) {
  // line 45: eiv_dest_rdy,
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("eiv_dest_rdy"), 45, 2), nullptr)
      << "eiv_dest_rdy at line 45";
}

TEST_F(FpuDivVTest, ReportsCompPortDeclarationNotInPortList) {
  // line 85: input div_dest_rdy; // divide result req accepted for CPX
  EXPECT_NE(findEvent(EventType::CompPortDeclarationNotInPortList, std::string_view("div_dest_rdy"), 85, 8), nullptr)
      << "div_dest_rdy at line 85";
}

TEST_F(FpuDivVTest, ReportsUnsupportedTypespec) {
  // line 221: fpu_div_ctl fpu_div_ctl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_div_ctl"), 221, 1), nullptr)
      << "fpu_div_ctl at line 221";
  // line 334: fpu_div_exp_dp fpu_div_exp_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_div_exp_dp"), 334, 1), nullptr)
      << "fpu_div_exp_dp at line 334";
  // line 382: fpu_div_frac_dp fpu_div_frac_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_div_frac_dp"), 382, 1), nullptr)
      << "fpu_div_frac_dp at line 382";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
