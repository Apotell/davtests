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
// Arguments: NyuziProcessor.hlc
// Source: tests/NyuziProcessor/hardware/core/defines.svh
// Source: tests/NyuziProcessor/hardware/testbench/soc_tb.sv
// Source: tests/NyuziProcessor/hardware/testbench/sim_sdmmc.sv
// Source: tests/NyuziProcessor/hardware/fpga/common/axi_async_bridge.sv
// Source: tests/NyuziProcessor/hardware/fpga/common/logic_analyzer.sv
//
// CompMultiplyDefinedPackage: package names are global across compilation units (Sec 3.13), so a second
// package with the same name collides with the first.
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).
// CompUnknownPort: a named port connection shall name a port of the instantiated module (Sec 23.3.2.2).
// CompImplicitPortConnectionUndeclared: .* is equivalent to an implicit .name connection for every port
// (Sec 23.3.2.4); only a port with a default value may be left out. These ports have no default, and it
// shall be an error if the name has not been declared before the connection (Sec 23.3.2.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class NyuziProcessorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "NyuziProcessor.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(NyuziProcessorTest, ReportsCompMultiplyDefinedPackage) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedPackage, std::string_view("defines")), nullptr)
      << "defines, reported without a position";
}

TEST_F(NyuziProcessorTest, ReportsCompMultiplyDefinedDesignUnit) {
  // hardware/core/defines.svh:416: interface io_bus_interface;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("io_bus_interface"), 416, 1), nullptr)
      << "io_bus_interface at hardware/core/defines.svh:416";
  // hardware/core/defines.svh:429: interface axi4_interface;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("axi4_interface"), 429, 1), nullptr)
      << "axi4_interface at hardware/core/defines.svh:429";
  // hardware/core/defines.svh:471: interface jtag_interface;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("jtag_interface"), 471, 1), nullptr)
      << "jtag_interface at hardware/core/defines.svh:471";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("defines")), nullptr)
      << "defines, reported without a position";
}

TEST_F(NyuziProcessorTest, ReportsCompUndefinedSystemFunction) {
  // hardware/testbench/soc_tb.sv:478: $c("fputc(", memory.sdram_data[(mem_dump_start + i) / 4][31:24], ",
  // VL_CVT_I_FP(", dump_fp, "));");
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 478, 17), nullptr)
      << "c at hardware/testbench/soc_tb.sv:478";
  // hardware/testbench/soc_tb.sv:479: $c("fputc(", memory.sdram_data[(mem_dump_start + i) / 4][23:16], ",
  // VL_CVT_I_FP(", dump_fp, "));");
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 479, 17), nullptr)
      << "c at hardware/testbench/soc_tb.sv:479";
  // hardware/testbench/soc_tb.sv:480: $c("fputc(", memory.sdram_data[(mem_dump_start + i) / 4][15:8], ", VL_CVT_I_FP(",
  // dump_fp, "));");
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 480, 17), nullptr)
      << "c at hardware/testbench/soc_tb.sv:480";
  // hardware/testbench/soc_tb.sv:481: $c("fputc(", memory.sdram_data[(mem_dump_start + i) / 4][7:0], ", VL_CVT_I_FP(",
  // dump_fp, "));");
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 481, 17), nullptr)
      << "c at hardware/testbench/soc_tb.sv:481";
  // hardware/testbench/sim_sdmmc.sv:196: $c("fseek(VL_CVT_I_FP(", block_fd, "), ",
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 196, 21), nullptr)
      << "c at hardware/testbench/sim_sdmmc.sv:196";
  // hardware/testbench/sim_sdmmc.sv:199: $c("fread(", block_buffer, ", 1, ", block_length, ", VL_CVT_I_FP(", block_fd,
  // "));");
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 199, 21), nullptr)
      << "c at hardware/testbench/sim_sdmmc.sv:199";
  // hardware/testbench/sim_sdmmc.sv:377: $c("fseek(VL_CVT_I_FP(", block_fd, "), ", transfer_address, ", SEEK_SET);");
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 377, 17), nullptr)
      << "c at hardware/testbench/sim_sdmmc.sv:377";
  // hardware/testbench/sim_sdmmc.sv:378: $c("fwrite(", block_buffer, ", 1, ", block_length, ", VL_CVT_I_FP(",
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c"), 378, 17), nullptr)
      << "c at hardware/testbench/sim_sdmmc.sv:378";
}

TEST_F(NyuziProcessorTest, ReportsCompUnknownPort) {
  // hardware/fpga/common/axi_async_bridge.sv:47: .write_clock(clk_s),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_clock"), 47, 10), nullptr)
      << "write_clock at hardware/fpga/common/axi_async_bridge.sv:47";
  // hardware/fpga/common/axi_async_bridge.sv:48: .write_enable(!write_address_full && axi_bus_s.m_awvalid),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_enable"), 48, 10), nullptr)
      << "write_enable at hardware/fpga/common/axi_async_bridge.sv:48";
  // hardware/fpga/common/axi_async_bridge.sv:51: .read_clock(clk_m),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_clock"), 51, 10), nullptr)
      << "read_clock at hardware/fpga/common/axi_async_bridge.sv:51";
  // hardware/fpga/common/axi_async_bridge.sv:52: .read_enable(!write_address_empty && axi_bus_m.s_awready),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_enable"), 52, 10), nullptr)
      << "read_enable at hardware/fpga/common/axi_async_bridge.sv:52";
  // hardware/fpga/common/axi_async_bridge.sv:67: .write_clock(clk_s),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_clock"), 67, 10), nullptr)
      << "write_clock at hardware/fpga/common/axi_async_bridge.sv:67";
  // hardware/fpga/common/axi_async_bridge.sv:68: .write_enable(!write_data_full && axi_bus_s.m_wvalid),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_enable"), 68, 10), nullptr)
      << "write_enable at hardware/fpga/common/axi_async_bridge.sv:68";
  // hardware/fpga/common/axi_async_bridge.sv:71: .read_clock(clk_m),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_clock"), 71, 10), nullptr)
      << "read_clock at hardware/fpga/common/axi_async_bridge.sv:71";
  // hardware/fpga/common/axi_async_bridge.sv:72: .read_enable(!write_data_empty && axi_bus_m.s_wready),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_enable"), 72, 10), nullptr)
      << "read_enable at hardware/fpga/common/axi_async_bridge.sv:72";
  // hardware/fpga/common/axi_async_bridge.sv:87: .write_clock(clk_m),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_clock"), 87, 10), nullptr)
      << "write_clock at hardware/fpga/common/axi_async_bridge.sv:87";
  // hardware/fpga/common/axi_async_bridge.sv:88: .write_enable(!write_response_full && axi_bus_m.s_bvalid),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_enable"), 88, 10), nullptr)
      << "write_enable at hardware/fpga/common/axi_async_bridge.sv:88";
  // hardware/fpga/common/axi_async_bridge.sv:91: .read_clock(clk_s),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_clock"), 91, 10), nullptr)
      << "read_clock at hardware/fpga/common/axi_async_bridge.sv:91";
  // hardware/fpga/common/axi_async_bridge.sv:92: .read_enable(!write_response_empty && axi_bus_s.m_bready),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_enable"), 92, 10), nullptr)
      << "read_enable at hardware/fpga/common/axi_async_bridge.sv:92";
  // hardware/fpga/common/axi_async_bridge.sv:107: .write_clock(clk_s),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_clock"), 107, 10), nullptr)
      << "write_clock at hardware/fpga/common/axi_async_bridge.sv:107";
  // hardware/fpga/common/axi_async_bridge.sv:108: .write_enable(!read_address_full && axi_bus_s.m_arvalid),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_enable"), 108, 10), nullptr)
      << "write_enable at hardware/fpga/common/axi_async_bridge.sv:108";
  // hardware/fpga/common/axi_async_bridge.sv:111: .read_clock(clk_m),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_clock"), 111, 10), nullptr)
      << "read_clock at hardware/fpga/common/axi_async_bridge.sv:111";
  // hardware/fpga/common/axi_async_bridge.sv:112: .read_enable(!read_address_empty && axi_bus_m.s_arready),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_enable"), 112, 10), nullptr)
      << "read_enable at hardware/fpga/common/axi_async_bridge.sv:112";
  // hardware/fpga/common/axi_async_bridge.sv:127: .write_clock(clk_m),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_clock"), 127, 10), nullptr)
      << "write_clock at hardware/fpga/common/axi_async_bridge.sv:127";
  // hardware/fpga/common/axi_async_bridge.sv:128: .write_enable(!read_data_full && axi_bus_m.s_rvalid),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("write_enable"), 128, 10), nullptr)
      << "write_enable at hardware/fpga/common/axi_async_bridge.sv:128";
  // hardware/fpga/common/axi_async_bridge.sv:131: .read_clock(clk_s),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_clock"), 131, 10), nullptr)
      << "read_clock at hardware/fpga/common/axi_async_bridge.sv:131";
  // hardware/fpga/common/axi_async_bridge.sv:132: .read_enable(!read_data_empty && axi_bus_s.m_rready),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("read_enable"), 132, 10), nullptr)
      << "read_enable at hardware/fpga/common/axi_async_bridge.sv:132";
}

TEST_F(NyuziProcessorTest, ReportsCompImplicitPortConnectionUndeclared) {
  // hardware/fpga/common/logic_analyzer.sv:74: .*);
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, std::string_view("tx_en"), 74, 9), nullptr)
      << "tx_en at hardware/fpga/common/logic_analyzer.sv:74";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
