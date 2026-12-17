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
// Arguments: GenerateRegion.hlc
// Source: tests/GenerateRegion/dut.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class GenerateRegionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "GenerateRegion.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(GenerateRegionTest, ReportsCompUndefinedVariable) {
  // line 12: always @ (posedge clk)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk"), 12, 23), nullptr) << "clk at line 12";
  // line 13: sync_pipe[0]<=in[N-1:0];
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("sync_pipe"), 13, 7), nullptr)
      << "sync_pipe at line 13";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("in"), 13, 21), nullptr) << "in at line 13";
  // line 15: always @ (posedge clk)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk"), 15, 26), nullptr) << "clk at line 15";
  // line 16: sync_pipe[i]<=sync_pipe[i-1];
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("sync_pipe"), 16, 10), nullptr)
      << "sync_pipe at line 16";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("sync_pipe"), 16, 24), nullptr)
      << "sync_pipe at line 16";
  // line 83: for (i = 0; i < MaskWidth; i++) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 83, 9), nullptr) << "i at line 83";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 83, 31), nullptr) << "i at line 83";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 83, 16), nullptr) << "i at line 83";
  // line 106: always @ (posedge clk or negedge nrst_in)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("clk"), 106, 23), nullptr)
      << "clk at line 106";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("nrst_in"), 106, 38), nullptr)
      << "nrst_in at line 106";
  // line 107: if(!nrst_in)
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("nrst_in"), 107, 11), nullptr)
      << "nrst_in at line 107";
}

TEST_F(GenerateRegionTest, ReportsUnsupportedTypespec) {
  // line 84: G1 u();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("G1"), 84, 7), nullptr) << "G1 at line 84";
  // line 115: asic_rsync #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_rsync"), 115, 5), nullptr)
      << "asic_rsync at line 115";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
