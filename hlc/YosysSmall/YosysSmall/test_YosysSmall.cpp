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

// Tests for tests/YosysSmall/*.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: small designs and their testbenches, each file its own compilation unit (-fileunit, 3.12.1).
// Source under test: tests/YosysSmall/*.v; the lines checked are quoted with each test.
// Checked:
//   - cic5_tb.v, dspmac_16_40_tb.v and pwm256_tb.v each define module tb; definition names are global across
//     compilation units and shall not be defined twice (3.13): CompMultiplyDefinedDesignUnit, at tb (line 6 of
//     dspmac_16_40_tb.v and of pwm256_tb.v)
//   - dspmac_16_40_tb.v: '`include "constants.vams"' (line 4) names a file that is not part of the test suite
//     (22.4): PpCannotOpenIncludeFile, at constants.vams
//   - dspmac_16_40_tb.v: 'dspmac_16_40 dut(...);' (line 19) names a module defined nowhere (23.3.2):
//     UnsupportedTypespec, at dspmac_16_40
//   - The modules cic5, crc32, latch, pwm256 and tb are defined; dout of latch is a variable, din and gate nets;
//     the ports of crc32 in list order
// Not checked:
//   - SignedUnsignedPortConn on the signed actuals of dut: dspmac_16_40 is not defined, so it has no ports whose
//     signedness could differ (a false positive)

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysSmallTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysSmall.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 3.13: dspmac_16_40_tb.v line 6 and pwm256_tb.v line 6, 'module tb' -- cic5_tb.v defines tb first.
TEST_F(YosysSmallTest, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("tb"), 6, 1), nullptr)
      << "3.13: the module tb is defined again";
}

// 22.4: dspmac_16_40_tb.v line 4, '`include "constants.vams"' -- not in the test suite.
TEST_F(YosysSmallTest, ReportsPpCannotOpenIncludeFile) {
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("constants.vams"), 4, 1), nullptr)
      << "22.4: the included file constants.vams does not exist";
}

// 23.3.2: dspmac_16_40_tb.v line 19, 'dspmac_16_40 dut(...);' -- dspmac_16_40 is defined nowhere.
TEST_F(YosysSmallTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dspmac_16_40"), 19, 1), nullptr)
      << "23.3.2: the module dspmac_16_40 instantiated at line 19 is not defined";
}

// 23.2: one module per file.
TEST_F(YosysSmallTest, AllModulesAreDefined) {
  for (std::string_view name : {"cic5", "crc32", "latch", "pwm256", "tb"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 23.2.2.3: latch.v line 7, 'module latch(input [7:0] din, input gate, output reg [7:0] dout);'
TEST_F(YosysSmallTest, LatchDoutIsAVariable) {
  const hldb::Module *const module = getModule("latch");
  ASSERT_NE(module, nullptr) << "module 'latch' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: din is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din", module->getVariables()), nullptr)
        << "6.5: din is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("gate", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'gate' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "6.9.1: gate is 1 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("gate", module->getVariables()), nullptr)
        << "6.5: gate is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("dout", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'dout' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: dout is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("dout", module->getNets()), nullptr) << "6.5: dout is a variable, not a net";
  }
}

// 23.2.2.2: crc32.v line 8, 'module crc32 (input [7:0] din, input clk, input rst_n, output [31:0] dout);'
TEST_F(YosysSmallTest, PortsOfCrc32) {
  const hldb::Module *const module = getModule("crc32");
  ASSERT_NE(module, nullptr) << "module 'crc32' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"din", vpiInput},
      {"clk", vpiInput},
      {"rst_n", vpiInput},
      {"dout", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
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
