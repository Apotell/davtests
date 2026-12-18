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
// Arguments: sparc_exu_shft.v.hlc
// Source: tests/UtdSV/sparc_exu_shft.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SparcExuShftVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sparc_exu_shft.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SparcExuShftVTest, ReportsUnsupportedTypespec) {
  // line 79: dp_mux2es #(64) mux_shiftout(.dout(shft_alu_shift_out_e[63:0]), .in0(lshift1[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_mux2es"), 79, 4), nullptr)
      << "dp_mux2es at line 79";
  // line 85: dp_mux2es #(32) mux_rshift_extend(.dout(rshifterinput[63:32]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_mux2es"), 85, 4), nullptr)
      << "dp_mux2es at line 85";
  // line 94: mux4ds #(64) mux_right16(.dout(rshift16[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 94, 4), nullptr)
      << "mux4ds at line 94";
  // line 103: mux4ds #(64) mux_right4(.dout(rshift4[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 103, 4), nullptr)
      << "mux4ds at line 103";
  // line 112: mux4ds #(64) mux_right1(.dout(rshift1[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 112, 4), nullptr)
      << "mux4ds at line 112";
  // line 123: dp_buffer #(64) buf_rshiftin(.dout(rshifterinput_b1[63:0]), .in(rshifterinput[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 123, 4), nullptr)
      << "dp_buffer at line 123";
  // line 124: dp_buffer #(64) buf_rshift16(.dout(rshift16_b1[63:0]), .in(rshift16[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 124, 4), nullptr)
      << "dp_buffer at line 124";
  // line 125: dp_buffer #(64) buf_rshift4(.dout(rshift4_b1[63:0]), .in(rshift4[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 125, 4), nullptr)
      << "dp_buffer at line 125";
  // line 128: mux4ds #(64) mux_left16(.dout(lshift16[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 128, 4), nullptr)
      << "mux4ds at line 128";
  // line 137: mux4ds #(64) mux_left4(.dout(lshift4[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 137, 4), nullptr)
      << "mux4ds at line 137";
  // line 146: mux4ds #(64) mux_left1(.dout(lshift1[63:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux4ds"), 146, 4), nullptr)
      << "mux4ds at line 146";
  // line 157: dp_buffer #(64) buf_lshiftin(.dout(shifter_input_b1[63:0]), .in(shifter_input[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 157, 4), nullptr)
      << "dp_buffer at line 157";
  // line 158: dp_buffer #(64) buf_lshift16(.dout(lshift16_b1[63:0]), .in(lshift16[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 158, 4), nullptr)
      << "dp_buffer at line 158";
  // line 159: dp_buffer #(64) buf_lshift4(.dout(lshift4_b1[63:0]), .in(lshift4[63:0]));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dp_buffer"), 159, 4), nullptr)
      << "dp_buffer at line 159";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
