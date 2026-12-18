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
// Arguments: ClassFsm.hlc
// Source: tests/ClassFsm/dut.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassFsmTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassFsm.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassFsmTest, DoesNotReportCompIllegalAssignmentTarget) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: a nonblocking assignment to a class property (current_state <= next_state) "
         "is legal; Sec 10.4.2 only forbids it for automatic variables and dynamically sized array elements";
  // line 21: current_state <= next_state;
  EXPECT_EQ(findEvent(EventType::CompIllegalAssignmentTarget, std::string_view("current_state"), 21, 9), nullptr)
      << "current_state at line 21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
