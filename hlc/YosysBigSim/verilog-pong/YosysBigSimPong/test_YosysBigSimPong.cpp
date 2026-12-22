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

// Tests for tests/YosysBigSim/verilog-pong/rtl/*.v, tests/YosysBigSim/verilog-pong/sim/bench.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a Pong game with its testbench, each file its own compilation unit (-fileunit, 3.12.1).
// Source under test: tests/YosysBigSim/verilog-pong/rtl/*.v and sim/bench.v; the lines checked are quoted with
// each test.
// Checked:
//   - rtl/data.v and rtl/front_rom.v both define module font_rom; definition names are global across compilation
//     units and shall not be defined twice (3.13): CompMultiplyDefinedDesignUnit, at font_rom of rtl/front_rom.v
//     line 1
//   - '`undef WRITE_FRAMES_PPM' (sim/bench.v line 5) undefines a macro that is not defined, which may issue a
//     warning (22.5.2): PpUndefUnkownMacro, at WRITE_FRAMES_PPM
//   - The modules of rtl/ and sim/bench.v are defined
//   - 'top UUT (clk, reset, btn1, btn2, hsync, vsync, rgb);' (sim/bench.v lines 16-24): seven connections by
//     position, to reg and wire declarations (23.3.2.1)
//   - The instances of top (rtl/top.v lines 35-53) and its local parameters new, play, over (6.20.4)
// Not checked:
//   - The rest of the game logic

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/ref_instance.h>
#include <hldb/variable.h>

namespace hlc {

class YosysBigSimPongTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysBigSimPong.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 3.13: rtl/front_rom.v line 1, 'module font_rom' -- font_rom is defined in rtl/data.v too.
TEST_F(YosysBigSimPongTest, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("font_rom"), 1, 1), nullptr)
      << "3.13: the module font_rom is defined twice";
}

// 22.5.2: sim/bench.v line 5, '`undef WRITE_FRAMES_PPM' -- the macro is not defined.
TEST_F(YosysBigSimPongTest, ReportsPpUndefUnkownMacro) {
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("WRITE_FRAMES_PPM"), 5, 8), nullptr)
      << "22.5.2: the macro WRITE_FRAMES_PPM is not defined";
}

// 23.2: the modules of rtl/ and the module testbench of sim/bench.v.
TEST_F(YosysBigSimPongTest, AllModulesAreDefined) {
  for (std::string_view name : {"font_rom", "debounce", "pong_graph", "text_graph", "top", "vga_sync", "testbench"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 23.3.2.1: sim/bench.v lines 16-24, 'top UUT (clk, reset, btn1, btn2, hsync, vsync, rgb);' with
// 'reg clk, reset; reg [1:0] btn1; reg [1:0] btn2; wire hsync, vsync; wire [2:0] rgb;'
TEST_F(YosysBigSimPongTest, TestbenchInstantiatesTop) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("UUT", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'UUT' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'UUT' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top")) << "23.3.2: UUT is an instance of top";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 7u) << "23.3.2.1: 7 connections by position";
  {
    // Connection by position 0: clk.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(0);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 0 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 0 connects clk";
  }
  {
    // Connection by position 1: reset.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("reset", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'reset' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 1 connects reset";
  }
  {
    // Connection by position 2: btn1.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 2 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("btn1", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'btn1' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 2 connects btn1";
  }
  {
    // Connection by position 3: btn2.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(3);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 3 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("btn2", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'btn2' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 3 connects btn2";
  }
  {
    // Connection by position 4: hsync.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(4);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 4 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("hsync", module->getNets());
    ASSERT_NE(expected, nullptr) << "'hsync' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.1: position 4 connects hsync";
  }
  {
    // Connection by position 5: vsync.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(5);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 5 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("vsync", module->getNets());
    ASSERT_NE(expected, nullptr) << "'vsync' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.1: position 5 connects vsync";
  }
  {
    // Connection by position 6: rgb.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(6);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 6 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rgb", module->getNets());
    ASSERT_NE(expected, nullptr) << "'rgb' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.1: position 6 connects rgb";
  }
}

// 23.3.2: rtl/top.v lines 35-53, the instances of top.
TEST_F(YosysBigSimPongTest, TopInstances) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"p0", "debounce"},     {"p1", "debounce"},         {"p2", "debounce"},           {"p3", "debounce"},
      {"text", "text_graph"}, {"vsync_unit", "vga_sync"}, {"graph_unit", "pong_graph"},
  };
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance =
        hldb::findByName<hldb::RefInstance>(e.m_instance, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_instance << "' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "the type of '" << e.m_instance << "' is not a module";
    EXPECT_EQ(type->getDefName(), e.m_defName) << "23.3.2: " << e.m_instance << " is an instance of " << e.m_defName;
    EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module " << e.m_defName << " is defined in the file";
  }
}

// 6.20.4: rtl/top.v lines 12-15, 'localparam [1:0] new = 2'b00, play = 2'b01, over = 2'b10;'
TEST_F(YosysBigSimPongTest, TopStateLocalparams) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"new", "2'b00"},
      {"play", "2'b01"},
      {"over", "2'b10"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_TRUE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
