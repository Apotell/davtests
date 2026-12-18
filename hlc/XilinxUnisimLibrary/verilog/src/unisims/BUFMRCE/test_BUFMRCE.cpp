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
// Arguments: BUFMRCE.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/BUFMRCE.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BUFMRCETest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BUFMRCE.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BUFMRCETest, ReportsUnsupportedTypespec) {
  // line 83: BUFGCTRL #(.INIT_OUT(1'b0), .PRESELECT_I0("TRUE"), .PRESELECT_I1("FALSE")) B1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCTRL"), 83, 5), nullptr)
      << "BUFGCTRL at line 83";
  // line 87: INV I1 (.I(delay_CE ^ IS_CE_INVERTED_BIN), .O(NCE));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("INV"), 87, 5), nullptr) << "INV at line 87";
  // line 90: BUFGCTRL #(.INIT_OUT(1'b1), .PRESELECT_I0("TRUE"), .PRESELECT_I1("FALSE")) B2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUFGCTRL"), 90, 5), nullptr)
      << "BUFGCTRL at line 90";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
