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
// Arguments: TX_BITSLICE.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/TX_BITSLICE.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TXBITSLICETest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "TX_BITSLICE.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TXBITSLICETest, ReportsUnsupportedTypespec) {
  // line 421: SIP_TX_BITSLICE_D1 SIP_TX_BITSLICE_INST (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SIP_TX_BITSLICE_D1"), 421, 3), nullptr)
      << "SIP_TX_BITSLICE_D1 at line 421";
  // line 480: SIP_TX_BITSLICE_K2 SIP_TX_BITSLICE_INST (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SIP_TX_BITSLICE_K2"), 480, 3), nullptr)
      << "SIP_TX_BITSLICE_K2 at line 480";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
