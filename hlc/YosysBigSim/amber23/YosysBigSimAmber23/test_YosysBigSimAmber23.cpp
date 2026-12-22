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

// Tests for tests/YosysBigSim/amber23/rtl/*.v, tests/YosysBigSim/amber23/sim/bench.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: the Amber 23 ARM core with its testbench, each file its own compilation unit (-fileunit, 3.12.1).
// Source under test: tests/YosysBigSim/amber23/rtl/*.v and sim/bench.v; the lines checked are quoted with each
// test.
// Checked:
//   - rtl/a23_functions.v is meant to be included in a module after rtl/a23_localparams.v; compiled on its own,
//     its functions use names its compilation unit does not declare (the localparams USR, SVC, IRQ, FIRQ, OH_*,
//     and the condition codes AL, EQ, ... LE; lines 87-153), which is an error (23.9): CompUndefinedVariable, at
//     each name
//   - The seventeen modules of rtl/ and sim/bench.v are defined
//   - sim/bench.v: A23_BIT_PORTS is not defined, so the `else branch instantiates the core by position (lines
//     156-171): 'a23_core UUT (clk, i_irq, ...);' -- fourteen connections, to reg and wire declarations (23.3.2.1)
//   - testbench is instantiated nowhere, so it is a top-level module; a23_core is not (23.3.1)
// Not checked:
//   - The rest of the core, beyond its module definitions

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/ref_instance.h>
#include <hldb/variable.h>

namespace hlc {

class YosysBigSimAmber23Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysBigSimAmber23.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 23.9: rtl/a23_functions.v lines 87-153, compiled as its own compilation unit, uses names it does not declare.
TEST_F(YosysBigSimAmber23Test, ReportsCompUndefinedVariable) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"SVC", 88, 28},     {"OH_SVC", 88, 43}, {"IRQ", 89, 28},  {"OH_IRQ", 89, 43}, {"FIRQ", 90, 28},
      {"OH_FIRQ", 90, 43}, {"OH_USR", 91, 43}, {"USR", 102, 24}, {"SVC", 103, 24},   {"IRQ", 104, 24},
      {"FIRQ", 105, 24},   {"AL", 136, 33},    {"EQ", 137, 33},  {"NE", 138, 33},    {"CS", 139, 33},
      {"CC", 140, 33},     {"MI", 141, 33},    {"PL", 142, 33},  {"VS", 143, 33},    {"VC", 144, 33},
      {"HI", 146, 33},     {"LS", 147, 33},    {"GE", 149, 33},  {"LT", 150, 33},    {"GT", 152, 33},
      {"LE", 153, 33},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::CompUndefinedVariable, e.m_name, e.m_line, e.m_column), nullptr)
        << "23.9: " << e.m_name << " (rtl/a23_functions.v line " << e.m_line
        << ") is declared nowhere in the compilation unit";
  }
}

// 23.2: one module per file of rtl/, and the module testbench of sim/bench.v.
TEST_F(YosysBigSimAmber23Test, AllModulesAreDefined) {
  for (std::string_view name :
       {"a23_alu", "a23_barrel_shift", "a23_barrel_shift_fpga", "a23_cache", "a23_coprocessor", "a23_core",
        "a23_decode", "a23_decompile", "a23_execute", "a23_fetch", "a23_multiply", "a23_ram_register_bank",
        "a23_register_bank", "a23_wishbone", "generic_sram_byte_en", "generic_sram_line_en", "testbench"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 23.3.2.1, 22.6: sim/bench.v lines 156-171, the `else branch of `ifdef A23_BIT_PORTS;
// clk, i_irq, i_firq, i_system_rdy, i_wb_dat and globrst are reg, the others wire.
TEST_F(YosysBigSimAmber23Test, TestbenchInstantiatesTheCore) {
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("UUT", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'UUT' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of 'UUT' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("a23_core")) << "23.3.2: UUT is an instance of a23_core";
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 14u) << "23.3.2.1: 14 connections by position";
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
    // Connection by position 1: i_irq.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(1);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 1 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("i_irq", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'i_irq' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 1 connects i_irq";
  }
  {
    // Connection by position 2: i_firq.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(2);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 2 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("i_firq", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'i_firq' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 2 connects i_firq";
  }
  {
    // Connection by position 3: i_system_rdy.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(3);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 3 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("i_system_rdy", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'i_system_rdy' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 3 connects i_system_rdy";
  }
  {
    // Connection by position 4: o_wb_adr.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(4);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 4 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o_wb_adr", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o_wb_adr' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 4 connects o_wb_adr";
  }
  {
    // Connection by position 5: o_wb_sel.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(5);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 5 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o_wb_sel", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o_wb_sel' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 5 connects o_wb_sel";
  }
  {
    // Connection by position 6: o_wb_we.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(6);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 6 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o_wb_we", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o_wb_we' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected) << "23.3.2.1: position 6 connects o_wb_we";
  }
  {
    // Connection by position 7: i_wb_dat.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(7);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 7 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("i_wb_dat", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'i_wb_dat' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 7 connects i_wb_dat";
  }
  {
    // Connection by position 8: o_wb_dat.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(8);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 8 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o_wb_dat", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o_wb_dat' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 8 connects o_wb_dat";
  }
  {
    // Connection by position 9: o_wb_cyc.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(9);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 9 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o_wb_cyc", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o_wb_cyc' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 9 connects o_wb_cyc";
  }
  {
    // Connection by position 10: o_wb_stb.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(10);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 10 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("o_wb_stb", module->getNets());
    ASSERT_NE(expected, nullptr) << "'o_wb_stb' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 10 connects o_wb_stb";
  }
  {
    // Connection by position 11: i_wb_ack.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(11);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 11 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("i_wb_ack", module->getNets());
    ASSERT_NE(expected, nullptr) << "'i_wb_ack' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 11 connects i_wb_ack";
  }
  {
    // Connection by position 12: i_wb_err.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(12);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 12 is by position";
    const hldb::Net *const expected = hldb::findByName<hldb::Net>("i_wb_err", module->getNets());
    ASSERT_NE(expected, nullptr) << "'i_wb_err' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expected)
        << "23.3.2.1: position 12 connects i_wb_err";
  }
  {
    // Connection by position 13: globrst.
    const hldb::NamedArgument *const argument = instance->getArguments()->at(13);
    EXPECT_FALSE(argument->getConnByName()) << "23.3.2.1: connection 13 is by position";
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("globrst", module->getVariables());
    ASSERT_NE(expected, nullptr) << "'globrst' not declared";
    EXPECT_EQ(hldb::getActual<hldb::Variable>(argument->getHighConn()), expected)
        << "23.3.2.1: position 13 connects globrst";
  }
}

// 23.3.1: testbench is instantiated nowhere; a23_core is instantiated in testbench.
TEST_F(YosysBigSimAmber23Test, TestbenchIsTheTopLevelModule) {
  const hldb::Module *const testbench = getModule("testbench");
  ASSERT_NE(testbench, nullptr) << "module 'testbench' not found";
  EXPECT_TRUE(isTopLevel(testbench)) << "23.3.1: testbench is instantiated nowhere, so it is a top-level module";
  const hldb::Module *const core = getModule("a23_core");
  ASSERT_NE(core, nullptr) << "module 'a23_core' not found";
  EXPECT_FALSE(isTopLevel(core)) << "23.3.1: a23_core is instantiated in testbench";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
