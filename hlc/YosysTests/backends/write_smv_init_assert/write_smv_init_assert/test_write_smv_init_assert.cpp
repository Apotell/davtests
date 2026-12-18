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
// Arguments: write_smv_init_assert.hlc
// Source: tests/YosysTests/backends/write_smv_init_assert/top_clean.v
// Source: tests/YosysTests/backends/write_smv_init_assert/top.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// CompMultipleAssigningProcesses: an output port with an explicit data type is a variable (Sec 23.2.2.3);
// a variable written in an always_comb shall not be written by any other process (Sec 9.2.2.2), and a
// variable driven by a continuous assignment shall not be written procedurally (Sec 6.5).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class WriteSmvInitAssertTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_smv_init_assert.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WriteSmvInitAssertTest, ReportsCompMultiplyDefinedDesignUnit) {
  // write_smv_init_assert/top_clean.v:1: module top
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at write_smv_init_assert/top_clean.v:1";
}

TEST_F(WriteSmvInitAssertTest, ReportsCompMultipleAssigningProcesses) {
  // write_smv_init_assert/top.v:16: A = 0;
  EXPECT_NE(findEvent(EventType::CompMultipleAssigningProcesses, std::string_view("A"), 16, 9), nullptr)
      << "A at write_smv_init_assert/top.v:16";
  // write_smv_init_assert/top.v:17: cout = 0;
  EXPECT_NE(findEvent(EventType::CompMultipleAssigningProcesses, std::string_view("cout"), 17, 9), nullptr)
      << "cout at write_smv_init_assert/top.v:17";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
