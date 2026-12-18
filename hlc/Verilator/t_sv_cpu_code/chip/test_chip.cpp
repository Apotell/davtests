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
// Arguments: chip.hlc
// Source: tests/Verilator/t_sv_cpu_code/chip.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ChipTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "chip.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ChipTest, ReportsCompUndefinedVariable) {
  // line 14: NUMPADS = $size( pinout )
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("pinout"), 14, 22), nullptr)
      << "pinout at line 14";
}

TEST_F(ChipTest, ReportsUnsupportedTypespec) {
  // line 43: pads_if
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pads_if"), 43, 3), nullptr)
      << "pads_if at line 43";
  // line 48: pads
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pads"), 48, 3), nullptr) << "pads at line 48";
  // line 67: genbus_if
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("genbus_if"), 67, 3), nullptr)
      << "genbus_if at line 67";
  // line 71: adrdec
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("adrdec"), 71, 3), nullptr)
      << "adrdec at line 71";
  // line 85: cpu
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpu"), 85, 3), nullptr) << "cpu at line 85";
  // line 102: ports
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ports"), 102, 3), nullptr)
      << "ports at line 102";
  // line 120: ac
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ac"), 120, 3), nullptr) << "ac at line 120";
}

TEST_F(ChipTest, DoesNotReportCannotOverrideLocalParameter) {
  GTEST_SKIP() << "Known HLC defect, false positive: the instantiated definition declares NSLAVES as an overridable "
                  "parameter; the override .NSLAVES(NSLAVES) is resolved against a localparam of the same name in the "
                  "instantiating module instead of against the target (Sec 23.10.2)";
  // line 68: #( .NSLAVES(NSLAVES) )
  EXPECT_EQ(findEvent(EventType::CannotOverrideLocalParameter, std::string_view("NSLAVES"), 68, 8), nullptr)
      << "NSLAVES at line 68";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
