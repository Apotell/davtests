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
// Arguments: ContAssign.hlc
// Source: tests/ContAssign/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ContAssignTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ContAssign.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ContAssignTest, ReportsCompUndefinedVariable) {
  // line 5: wire ena = ~|clkcnt;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clkcnt"), 5, 16), nullptr)
      << "clkcnt at line 5";
  // line 7: wire #0.1 __debug_req_ready = debug_req_ready;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("debug_req_ready"), 7, 33), nullptr)
      << "debug_req_ready at line 7";
  // line 11: assign a = b;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("b"), 11, 14), nullptr) << "b at line 11";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
