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
// Arguments: AVLMM.hlc
// Source: tests/AVLMM/tb.sv
// Source: tests/AVLMM/test_program.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedPackage: a package import shall name a declared package (Sec 26.3).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AVLMMTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "AVLMM.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AVLMMTest, ReportsUnsupportedTypespec) {
  // tb.sv:11: avlm_avls_2x2 dut(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("avlm_avls_2x2"), 11, 4), nullptr)
      << "avlm_avls_2x2 at tb.sv:11";
}

TEST_F(AVLMMTest, ReportsCompUndefinedPackage) {
  // test_program.sv:15: import verbosity_pkg::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("verbosity_pkg"), 15, 11), nullptr)
      << "verbosity_pkg at test_program.sv:15";
  // test_program.sv:16: import avalon_mm_pkg::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("avalon_mm_pkg"), 16, 11), nullptr)
      << "avalon_mm_pkg at test_program.sv:16";
}

TEST_F(AVLMMTest, ReportsCompUndefinedVariable) {
  // test_program.sv:98: `MASTER``MASTER_ID.set_command_request(REQ_WRITE);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("REQ_WRITE"), 98, 39), nullptr)
      << "REQ_WRITE at test_program.sv:98";
  // test_program.sv:105: `MASTER``MASTER_ID.set_command_request(REQ_READ);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("REQ_READ"), 105, 39), nullptr)
      << "REQ_READ at test_program.sv:105";
  // test_program.sv:149: if (`SLAVE``SLAVE_ID.get_command_request() == REQ_WRITE) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("REQ_WRITE"), 149, 44), nullptr)
      << "REQ_WRITE at test_program.sv:149";
  // test_program.sv:177: `SLAVE``SLAVE_ID.set_response_request(REQ_READ);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("REQ_READ"), 177, 36), nullptr)
      << "REQ_READ at test_program.sv:177";
  // test_program.sv:496: print(VERBOSITY_ERROR, data_comparison_msg);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("VERBOSITY_ERROR"), 496, 19), nullptr)
      << "VERBOSITY_ERROR at test_program.sv:496";
  // test_program.sv:269: set_verbosity(VERBOSITY_INFO);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("VERBOSITY_INFO"), 269, 21), nullptr)
      << "VERBOSITY_INFO at test_program.sv:269";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
