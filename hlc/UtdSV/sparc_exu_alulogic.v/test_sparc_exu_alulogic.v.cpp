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
// Arguments: sparc_exu_alulogic.v.hlc
// Source: tests/UtdSV/sparc_exu_alulogic.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SparcExuAlulogicVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sparc_exu_alulogic.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SparcExuAlulogicVTest, ReportsUnsupportedTypespec) {
  // line 62: mux4ds #(64) logic_mux(.dout(logic_out[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 62, 4), nullptr)
      << "mux4ds at line 62";
  // line 73: dp_buffer #(64) rs1_data_buf(.dout(rs1_data_bf1[63:0]), .in(rs1_data[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 73, 1), nullptr)
      << "dp_buffer at line 73";
  // line 74: dp_buffer #(64) rs2_data_buf(.dout(rs2_data_bf1[63:0]), .in(rs2_data[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 74, 1), nullptr)
      << "dp_buffer at line 74";
  // line 78: dp_buffer #(32) rs2_data_buf2(.dout(mov_data[31:0]), .in(rs2_data_bf1[31:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 78, 4), nullptr)
      << "dp_buffer at line 78";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
