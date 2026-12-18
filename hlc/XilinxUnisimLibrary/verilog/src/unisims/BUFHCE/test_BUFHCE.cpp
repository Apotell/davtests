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
// Arguments: BUFHCE.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/BUFHCE.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BUFHCETest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BUFHCE.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BUFHCETest, ReportsUnsupportedTypespec) {
  // line 85: BUFGCTRL bufgctrl0_inst (.O(o_bufg_o),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCTRL"), 85, 5), nullptr)
      << "BUFGCTRL at line 85";
  // line 100: INV I1 (.I(delCE ^ IS_CE_INVERTED_BIN),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("INV"), 100, 5), nullptr) << "INV at line 100";
  // line 104: BUFGCTRL bufgctrl1_inst (.O(o_bufg1_o),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCTRL"), 104, 5), nullptr)
      << "BUFGCTRL at line 104";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
