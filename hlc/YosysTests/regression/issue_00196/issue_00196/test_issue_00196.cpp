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
// Arguments: issue_00196.hlc
// Source: tests/YosysTests/regression/issue_00196/top.v
// Source: tests/YosysTests/regression/issue_00196/testbench.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompTooManyPortConnections: an ordered port connection list shall not have more entries than the
// instantiated module has ports (Sec 23.3.2.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00196Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00196.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00196Test, ReportsUnsupportedTypespec) {
  // issue_00196/top.v:11: GP_LFOSC #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_LFOSC"), 11, 5), nullptr)
      << "GP_LFOSC at issue_00196/top.v:11";
  // issue_00196/top.v:27: GP_POR por(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("GP_POR"), 27, 5), nullptr)
      << "GP_POR at issue_00196/top.v:27";
}

TEST_F(Issue00196Test, ReportsCompTooManyPortConnections) {
  // issue_00196/testbench.v:21: top uut(clk,a,b,c,d,e,f);
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, std::string_view("uut"), 21, 27), nullptr)
      << "uut at issue_00196/testbench.v:21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
