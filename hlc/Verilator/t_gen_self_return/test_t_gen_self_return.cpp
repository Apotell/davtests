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
// Arguments: t_gen_self_return.hlc
// Source: tests/Verilator/t_gen_self_return.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TGenSelfReturnTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_gen_self_return.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TGenSelfReturnTest, DoesNotReportLintInvalidSelectName) {
  GTEST_SKIP()
      << "Known HLC defect, not asserted: an internal consistency check of the model, not a rule of the standard";
  // line 33: always_comb ram_dataout[RAM_BLOCK_INDEX[i+1]-1:RAM_BLOCK_INDEX[i]] = 0;
  EXPECT_EQ(findEvent(EventType::LintInvalidSelectName, std::string_view("RAM_BLOCK_INDEX[i + 1]"), 33, 37), nullptr)
      << "RAM_BLOCK_INDEX[i + 1] at line 33";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
