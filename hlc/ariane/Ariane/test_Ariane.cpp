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
// Arguments: Ariane.hlc
// Source: tests/ariane/src/fpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv
// Source: tests/ariane/tb/ariane_peripherals.sv
//
// SignedUnsignedPortConn: a signed expression is connected to an unsigned port, or the reverse; the
// connection is an assignment that changes how the value is interpreted (Sec 23.3.3, 11.8.1).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ArianeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Ariane.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ArianeTest, ReportsSignedUnsignedPortConn) {
  // src/fpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv:159: .Exp_in_DI (Exp_z_D ),
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("Exp_z_D"), 159, 4), nullptr)
      << "Exp_z_D at src/fpu/src/fpu_div_sqrt_mvp/hdl/div_sqrt_top_mvp.sv:159";
}

TEST_F(ArianeTest, ReportsUnsupportedTypespec) {
  // tb/ariane_peripherals.sv:262: apb_uart i_apb_uart (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("apb_uart"), 262, 9), nullptr)
      << "apb_uart at tb/ariane_peripherals.sv:262";
  // tb/ariane_peripherals.sv:343: xlnx_axi_clock_converter i_xlnx_axi_clock_converter_spi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("xlnx_axi_clock_converter"), 343, 9), nullptr)
      << "xlnx_axi_clock_converter at tb/ariane_peripherals.sv:343";
  // tb/ariane_peripherals.sv:424: xlnx_axi_quad_spi i_xlnx_axi_quad_spi (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("xlnx_axi_quad_spi"), 424, 9), nullptr)
      << "xlnx_axi_quad_spi at tb/ariane_peripherals.sv:424";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
