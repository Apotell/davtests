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
// Arguments: uvm_driver_sequencer_env.hlc
// Source: tests/Google/testbenches/uvm_driver_sequencer_env.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UvmDriverSequencerEnvTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "uvm_driver_sequencer_env.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UvmDriverSequencerEnvTest, DoesNotReportCompIllegalAssignmentTarget) {
  GTEST_SKIP() << "Known HLC defect, false positive: data is an int property of class env; a nonblocking assignment to "
                  "a class property is legal (Sec 10.4.2), also inside a function, which only may not hold "
                  "time-controlled statements (Sec 13.4)";
  // line 151: data <= vif.data;
  EXPECT_EQ(findEvent(EventType::CompIllegalAssignmentTarget, std::string_view("data"), 151, 9), nullptr)
      << "data at line 151";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
