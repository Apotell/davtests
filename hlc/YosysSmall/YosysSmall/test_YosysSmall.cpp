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

// Small designs and their testbenches, each file its own compilation unit (-fileunit; IEEE 1800-2023
// Sec 3.12.1).
//
// cic5_tb.v, dspmac_16_40_tb.v and pwm256_tb.v each define module tb. Definition names are global
// across compilation units and shall not be defined twice (Sec 3.13):
// - CompMultiplyDefinedDesignUnit for tb at dspmac_16_40_tb.v line 6 and pwm256_tb.v line 6.
//
// dspmac_16_40_tb.v:
//   `include "constants.vams"   // line 4: a file that is not part of the test suite (Sec 22.4)
//   dspmac_16_40 dut(clk, rst_n, opcode, a_bus, b_bus, result);   // line 19
// - PpCannotOpenIncludeFile for constants.vams,
// - UnsupportedTypespec for dspmac_16_40, not defined anywhere (Sec 23.3.2).
//
// HLC also warns SignedUnsignedPortConn on the signed actuals of dut. dspmac_16_40 is not defined, so it
// has no ports whose signedness could differ; that warning is not checked.
//
// Source: tests/YosysSmall/*.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysSmallTest, ReportsCompMultiplyDefinedDesignUnit) {
  // dspmac_16_40_tb.v line 6 and pwm256_tb.v line 6: module tb
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("tb"), 6, 1), nullptr)
      << "tb at line 6";
}

TEST_F(YosysSmallTest, ReportsPpCannotOpenIncludeFile) {
  // dspmac_16_40_tb.v line 4: `include "constants.vams"
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("constants.vams"), 4, 1), nullptr)
      << "constants.vams at line 4";
}

TEST_F(YosysSmallTest, ReportsUnsupportedTypespec) {
  // dspmac_16_40_tb.v line 19: dspmac_16_40 dut(...);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dspmac_16_40"), 19, 1), nullptr)
      << "dspmac_16_40 at line 19";
}

TEST_F(YosysSmallTest, AllModulesAreDefined) {
  // one module per file.
  for (std::string_view name : {"cic5", "crc32", "latch", "pwm256", "tb"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysSmallTest, LatchDoutIsAVariable) {
  // latch.v line 7: module latch(input [7:0] din, input gate, output reg [7:0] dout);
  const hldb::Module *const module = getModule("latch");
  ASSERT_NE(module, nullptr) << "module 'latch' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("din", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'din' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "din";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("din", module->getVariables()), nullptr)
        << "din is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("gate", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'gate' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 1u) << "gate";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("gate", module->getVariables()), nullptr)
        << "gate is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("dout", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'dout' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "dout";
    EXPECT_EQ(hldb::findByName<hldb::Net>("dout", module->getNets()), nullptr) << "dout is a variable, not a net";
  }
}

TEST_F(YosysSmallTest, PortsOfCrc32) {
  // crc32.v line 8: module crc32 (input [7:0] din, input clk, input rst_n, output [31:0] dout);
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
  ASSERT_EQ(module->getPorts()->size(), 4u);
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "port " << i;
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << expected[i].m_name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
