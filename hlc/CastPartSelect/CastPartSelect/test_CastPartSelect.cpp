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
// Arguments: CastPartSelect.hlc
// Source: tests/CastPartSelect/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CastPartSelectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CastPartSelect.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CastPartSelectTest, ReportsCompUndefinedVariable) {
  // line 5: if (int'(instr_rdata_i[31:20]) == CSR_MSTATUS) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("CSR_MSTATUS"), 5, 39), nullptr)
      << "CSR_MSTATUS at line 5";
  // line 6: csr_pipe_flush = 1'b1;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("csr_pipe_flush"), 6, 9), nullptr)
      << "csr_pipe_flush at line 6";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
