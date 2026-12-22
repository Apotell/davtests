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

// A Pong game with its testbench, each file its own compilation unit (-fileunit; IEEE 1800-2023
// Sec 3.12.1).
//
// rtl/data.v and rtl/front_rom.v both define module font_rom. Definition names are global across
// compilation units and shall not be defined twice (Sec 3.13):
// - CompMultiplyDefinedDesignUnit for font_rom at rtl/front_rom.v line 1.
//
// sim/bench.v undefines a macro that is not defined, which may issue a warning (Sec 22.5.2):
//   `undef WRITE_FRAMES_PPM   // line 5
// - PpUndefUnkownMacro (warning) for WRITE_FRAMES_PPM.
//
// sim/bench.v: top UUT (clk, reset, btn1, btn2, hsync, vsync, rgb);   // lines 16-24
//
// Source: tests/YosysBigSim/verilog-pong/rtl/*.v, tests/YosysBigSim/verilog-pong/sim/bench.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysBigSimPongTest, ReportsCompMultiplyDefinedDesignUnit) {
  // rtl/front_rom.v line 1: module font_rom
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("font_rom"), 1, 1), nullptr)
      << "font_rom at line 1";
}

TEST_F(YosysBigSimPongTest, ReportsPpUndefUnkownMacro) {
  // sim/bench.v line 5: `undef WRITE_FRAMES_PPM
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("WRITE_FRAMES_PPM"), 5, 8), nullptr)
      << "WRITE_FRAMES_PPM at line 5";
}

TEST_F(YosysBigSimPongTest, AllModulesAreDefined) {
  // the modules of rtl/ and the testbench of sim/bench.v.
  for (std::string_view name : {"font_rom", "debounce", "pong_graph", "text_graph", "top", "vga_sync", "testbench"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysBigSimPongTest, TestbenchInstantiatesTop) {
  // sim/bench.v: reg clk, reset; reg [1:0] btn1; reg [1:0] btn2; wire hsync, vsync; wire [2:0] rgb;
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("UUT", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'UUT' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'UUT' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("top"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 7u);
  {
    // Connection by position 0: clk.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(0);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("clk", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'clk' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position 0";
  }
  {
    // Connection by position 1: reset.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("reset", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'reset' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position 1";
  }
  {
    // Connection by position 2: btn1.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("btn1", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'btn1' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position 2";
  }
  {
    // Connection by position 3: btn2.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(3);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("btn2", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'btn2' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected) << "position 3";
  }
  {
    // Connection by position 4: hsync.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(4);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("hsync", module->getNets());
    ASSERT_NE(expected, nullptr) << "'hsync' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "position 4";
  }
  {
    // Connection by position 5: vsync.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(5);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("vsync", module->getNets());
    ASSERT_NE(expected, nullptr) << "'vsync' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "position 5";
  }
  {
    // Connection by position 6: rgb.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(6);
    EXPECT_FALSE(argument->getConnByName());
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("rgb", module->getNets());
    ASSERT_NE(expected, nullptr) << "'rgb' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "position 6";
  }
}

TEST_F(YosysBigSimPongTest, TopInstances) {
  // rtl/top.v lines 35-53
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
    EXPECT_EQ(type->getDefName(), e.m_defName) << e.m_instance;
    EXPECT_NE(type->getModule(), nullptr) << "the type of '" << e.m_instance << "' names no definition";
  }
}

TEST_F(YosysBigSimPongTest, TopStateLocalparams) {
  // rtl/top.v lines 12-15: localparam [1:0] new = 2'b00, play = 2'b01, over = 2'b10;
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
    EXPECT_TRUE(parameter->getLocalParam()) << e.m_name;
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << e.m_name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
