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
// Arguments: PCIE4CE4.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/PCIE4CE4.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PCIE4CE4Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PCIE4CE4.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PCIE4CE4Test, ReportsUnsupportedTypespec) {
  // line 13227: SIP_PCIE4CE4 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SIP_PCIE4CE4"), 13227, 3), nullptr)
      << "SIP_PCIE4CE4 at line 13227";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
