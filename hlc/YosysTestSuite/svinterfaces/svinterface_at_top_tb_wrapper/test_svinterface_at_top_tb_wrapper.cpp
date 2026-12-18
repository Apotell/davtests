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
// Arguments: svinterface_at_top_tb_wrapper.hlc
// Source: tests/YosysTestSuite/svinterfaces/svinterface_at_top_tb_wrapper.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SvinterfaceAtTopTbWrapperTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "svinterface_at_top_tb_wrapper.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SvinterfaceAtTopTbWrapperTest, ReportsUnsupportedTypespec) {
  // line 21: TopModule u_dut (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("TopModule"), 21, 3), nullptr)
      << "TopModule at line 21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
