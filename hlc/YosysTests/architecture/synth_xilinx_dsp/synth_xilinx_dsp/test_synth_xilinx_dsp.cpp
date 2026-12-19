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
// Arguments: synth_xilinx_dsp.hlc
// Source: tests/YosysTests/architecture/synth_xilinx_dsp/mul_25s_18s_keepABP_.v
// Source: tests/YosysTests/architecture/synth_xilinx_dsp/mul_32_32_keepB_.v
// Source: tests/YosysTests/architecture/synth_xilinx_dsp/ug901a.v
// Source: tests/YosysTests/architecture/synth_xilinx_dsp/ug901b.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SynthXilinxDspTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "synth_xilinx_dsp.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SynthXilinxDspTest, ReportsCompMultiplyDefinedDesignUnit) {
  // synth_xilinx_dsp/mul_25s_18s_keepABP_.v:25: module __test ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("__test"), 25, 1), nullptr)
      << "__test at synth_xilinx_dsp/mul_25s_18s_keepABP_.v:25";
  // synth_xilinx_dsp/mul_32_32_keepB_.v:25: module __test ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("__test"), 25, 1), nullptr)
      << "__test at synth_xilinx_dsp/mul_32_32_keepB_.v:25";
  // synth_xilinx_dsp/ug901a.v:45: module __test ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("__test"), 45, 1), nullptr)
      << "__test at synth_xilinx_dsp/ug901a.v:45";
  // synth_xilinx_dsp/ug901b.v:102: module __test ;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("__test"), 102, 1), nullptr)
      << "__test at synth_xilinx_dsp/ug901b.v:102";
}

// A signed actual connected to an unsigned port (or the reverse) is legal, the value being converted as
// in an assignment (IEEE 1800-2023 23.3.3.8); HLC warns about the signedness difference.
TEST_F(SynthXilinxDspTest, ReportsSignedUnsignedPortConn) {
  // synth_xilinx_dsp/ug901b.v:27: datain,
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("datain"), 27, 2), nullptr)
      << "datain at synth_xilinx_dsp/ug901b.v:27";
}

// A signed actual connected to an unsigned port (or the reverse) is legal, the value being converted as
// in an assignment (IEEE 1800-2023 23.3.3.8); HLC warns about the signedness difference.
TEST_F(SynthXilinxDspTest, ReportsSignedUnsignedPortConn2) {
  // synth_xilinx_dsp/ug901b.v:28: shifterout);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("shifterout"), 28, 2), nullptr)
      << "shifterout at synth_xilinx_dsp/ug901b.v:28";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
