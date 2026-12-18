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
// Arguments: t_mem_packed_assign.hlc
// Source: tests/Verilator/t_mem_packed_assign.v
//
// CompMultipleAssigningProcesses: an output port with an explicit data type is a variable (Sec 23.2.2.3);
// a variable written in an always_comb shall not be written by any other process (Sec 9.2.2.2), and a
// variable driven by a continuous assignment shall not be written procedurally (Sec 6.5).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMemPackedAssignTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_mem_packed_assign.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TMemPackedAssignTest, ReportsCompMultipleAssigningProcesses) {
  // line 19: logic [31:0] arr2_c; initial arr2_c = 0;
  EXPECT_NE(findEvent(EventType::CompMultipleAssigningProcesses, std::string_view("arr2_c"), 19, 33), nullptr)
      << "arr2_c at line 19";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
