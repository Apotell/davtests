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
// Arguments: StructStructHierPath.hlc
// Source: tests/StructStructHierPath/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
//
// ctl_t is declared in package riscv_isa_pkg, but the module imports it only in its body; an import in the
// body does not apply to the port list of the module header (Sec 26.4), so ctl_t is unknown there.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class StructStructHierPathTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "StructStructHierPath.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(StructStructHierPathTest, ReportsUnsupportedTypespec) {
  // line 28: module r5p_wbu (input ctl_t ctl);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ctl_t"), 28, 24), nullptr)
      << "ctl_t at line 28";
}

TEST_F(StructStructHierPathTest, ReportsCompUndefinedVariable) {
  // line 31: always_ff @(posedge clk)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk"), 31, 23), nullptr) << "clk at line 31";
  // line 32: if (rst) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("rst"), 32, 7), nullptr) << "rst at line 32";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
