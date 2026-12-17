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
// Arguments: Assignments.hlc
// Source: tests/Assignments/dut.sv
//
// CompUndefinedClass: an out-of-block method declaration names a class that is not declared
// (Sec 8.24).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1); an output port
// without a port kind is a net (Sec 23.2.2.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AssignmentsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Assignments.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AssignmentsTest, ReportsCompUndefinedClass) {
  // line 5: function void uvm_packer::get_packed_bits(ref bit unsigned stream[]);
  EXPECT_NE(findEvent(EventType::CompUndefinedClass, std::string_view("uvm_packer"), 5, 17), nullptr)
      << "uvm_packer at line 5";
}

TEST_F(AssignmentsTest, ReportsCompUndefinedVariable) {
  // line 15: m_bits[31:0] = m_pack_iter;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("m_bits"), 15, 5), nullptr)
      << "m_bits at line 15";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("m_pack_iter"), 15, 21), nullptr)
      << "m_pack_iter at line 15";
  // line 17: a <= #1 idle;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 17, 5), nullptr) << "a at line 17";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("idle"), 17, 13), nullptr)
      << "idle at line 17";
  // line 18: nba <= next_nba;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("nba"), 18, 5), nullptr) << "nba at line 18";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("next_nba"), 18, 12), nullptr)
      << "next_nba at line 18";
  // line 19: bb = #1 toto;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("bb"), 19, 5), nullptr) << "bb at line 19";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("toto"), 19, 13), nullptr)
      << "toto at line 19";
}

TEST_F(AssignmentsTest, ReportsIllegalWireLhs) {
  // line 16: o += 1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o"), 16, 5), nullptr) << "o at line 16";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
