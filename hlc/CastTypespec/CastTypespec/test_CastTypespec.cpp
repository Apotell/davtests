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
// Arguments: CastTypespec.hlc
// Source: tests/CastTypespec/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CastTypespecTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CastTypespec.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CastTypespecTest, ReportsCompUndefinedVariable) {
  // line 18: a_size: top_pkg::TL_SZW'(WordSize)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("WordSize"), 18, 35), nullptr)
      << "WordSize at line 18";
  // line 37: if (selected_hart < (HartSelLen+1)'(NrHarts)) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("selected_hart"), 37, 9), nullptr)
      << "selected_hart at line 37";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("NrHarts"), 37, 41), nullptr)
      << "NrHarts at line 37";
  // line 38: resumereq_o= dmcontrol_q.resumereq;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("resumereq_o"), 38, 7), nullptr)
      << "resumereq_o at line 38";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
