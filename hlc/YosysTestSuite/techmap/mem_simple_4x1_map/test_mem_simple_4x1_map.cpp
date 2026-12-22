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

// Tests for tests/YosysTestSuite/techmap/mem_simple_4x1_map.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a memory techmap: escaped module names, and a generator module that instantiates itself under a
// generate condition. Source under test: tests/YosysTestSuite/techmap/mem_simple_4x1_map.v (152 lines); the lines
// checked are quoted with each test. Checked:
//   - 'MEM4X1 _TECHMAP_REPLACE_ (...);' (line 141) names the cell of the target library, defined in
//     mem_simple_4x1_cells.v, which is compiled with this file; MEM4X1 is instantiated, so it is not a
//     top-level module (23.3.1)
//   - The modules \$mem and \$__mem_4x1_generator are defined, named without the backslash (5.6.1)
//   - $mem is instantiated nowhere, so it is a top-level module; the generator is instantiated in $mem (23.3.1)
//   - The parameters and ports of both modules; RD_DATA is declared 'output reg', a variable (23.2.2.3)
// Not checked:
//   - The self-instantiation of the generator, which is legal under a generate condition (27.5): it needs
//     elaboration

#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestSuiteMemSimple4x1MapVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "mem_simple_4x1_map.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 23.3.1: line 141, 'MEM4X1 _TECHMAP_REPLACE_ (...);' -- MEM4X1 (mem_simple_4x1_cells.v) is instantiated in
// the generator, so it is not a top-level module.
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, Mem4x1IsInstantiatedInTheGenerator) {
  const hldb::Module *const cell = getModule("MEM4X1");
  ASSERT_NE(cell, nullptr) << "module 'MEM4X1' not found";
  EXPECT_FALSE(isTopLevel(cell)) << "23.3.1: MEM4X1 is instantiated in $__mem_4x1_generator";
}

// 5.6.1: line 2, 'module \$mem', and line 97, 'module \$__mem_4x1_generator' -- escaped names.
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, AllModulesAreDefined) {
  for (std::string_view name : {"$mem", "$__mem_4x1_generator"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 23.3.1: $mem is instantiated nowhere; the generator is instantiated in $mem.
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, MemIsTheOnlyTopLevelModule) {
  const hldb::Module *const mem = getModule("$mem");
  ASSERT_NE(mem, nullptr) << "module '$mem' not found";
  EXPECT_TRUE(isTopLevel(mem)) << "23.3.1: $mem is instantiated nowhere, so it is a top-level module";
  const hldb::Module *const generator = getModule("$__mem_4x1_generator");
  ASSERT_NE(generator, nullptr) << "module '$__mem_4x1_generator' not found";
  EXPECT_FALSE(isTopLevel(generator)) << "23.3.1: the generator is instantiated in $mem";
}

// 6.20.2: lines 3-15, the parameters of $mem and their defaults.
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, ParametersOfMem) {
  const hldb::Module *const module = getModule("$mem");
  ASSERT_NE(module, nullptr) << "module '$mem' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"MEMID", "\"\""}, {"SIZE", "256"},   {"OFFSET", "0"},   {"ABITS", "8"},
      {"WIDTH", "8"},    {"RD_PORTS", "1"}, {"WR_PORTS", "1"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 23.2.2.1: line 2, the list of ports of $mem; lines 19-27, their directions.
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, PortsOfMem) {
  const hldb::Module *const module = getModule("$mem");
  ASSERT_NE(module, nullptr) << "module '$mem' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"RD_CLK", vpiInput}, {"RD_EN", vpiInput}, {"RD_ADDR", vpiInput}, {"RD_DATA", vpiOutput},
      {"WR_CLK", vpiInput}, {"WR_EN", vpiInput}, {"WR_ADDR", vpiInput}, {"WR_DATA", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 8u) << "23.2.2: 8 ports";
  for (size_t i = 0; i < 8u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 23.2.2.3: line 22, 'output reg [RD_PORTS*WIDTH-1:0] RD_DATA;'
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, RdDataIsAVariable) {
  const hldb::Module *const mem = getModule("$mem");
  ASSERT_NE(mem, nullptr) << "module '$mem' not found";
  EXPECT_NE(hldb::findByName<hldb::Variable>("RD_DATA", mem->getVariables()), nullptr)
      << "23.2.2.3: RD_DATA is declared with the data type reg, so it is a variable";
}

// 6.20.2: lines 98-99, the parameters of the generator and their defaults.
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, ParametersOfTheGenerator) {
  const hldb::Module *const module = getModule("$__mem_4x1_generator");
  ASSERT_NE(module, nullptr) << "module '$__mem_4x1_generator' not found";
  struct Expected {
    std::string_view m_name;
    std::string_view m_value;
  };
  const Expected expected[] = {
      {"ABITS", "4"},
      {"SIZE", "16"},
  };
  for (const Expected &e : expected) {
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(e.m_name, module->getParameters());
    ASSERT_NE(parameter, nullptr) << "parameter '" << e.m_name << "' not found";
    EXPECT_FALSE(parameter->getLocalParam()) << "6.20.4: " << e.m_name << " is not a local parameter";
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << "6.20.2: the default value of " << e.m_name;
  }
}

// 23.2.2.1: line 97, the list of ports of the generator; lines 101-103, their directions.
TEST_F(YosysTestSuiteMemSimple4x1MapVTest, PortsOfTheGenerator) {
  const hldb::Module *const module = getModule("$__mem_4x1_generator");
  ASSERT_NE(module, nullptr) << "module '$__mem_4x1_generator' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"CLK", vpiInput},     {"RD_ADDR", vpiInput}, {"RD_DATA", vpiOutput},
      {"WR_ADDR", vpiInput}, {"WR_DATA", vpiInput}, {"WR_EN", vpiInput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 6u) << "23.2.2: 6 ports";
  for (size_t i = 0; i < 6u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
