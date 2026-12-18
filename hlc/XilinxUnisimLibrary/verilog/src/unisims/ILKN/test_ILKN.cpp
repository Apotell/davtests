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
// Arguments: ILKN.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/ILKN.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ILKNTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ILKN.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ILKNTest, ReportsUnsupportedTypespec) {
  // line 1354: SIP_ILKN_ES2 SIP_ILKN_INST (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SIP_ILKN_ES2"), 1354, 3), nullptr)
      << "SIP_ILKN_ES2 at line 1354";
  // line 1607: SIP_ILKN SIP_ILKN_INST (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SIP_ILKN"), 1607, 3), nullptr)
      << "SIP_ILKN at line 1607";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
