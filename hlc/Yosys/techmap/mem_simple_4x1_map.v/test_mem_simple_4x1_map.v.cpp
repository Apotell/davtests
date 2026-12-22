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

// A memory techmap with a recursive generator module (IEEE 1800-2023 Sec 23.2, Sec 27.5):
//
//   module \$mem (RD_CLK, RD_EN, RD_ADDR, RD_DATA, WR_CLK, WR_EN, WR_ADDR, WR_DATA);
//     parameter MEMID = ""; parameter SIZE = 256; parameter OFFSET = 0; parameter ABITS = 8;
//     parameter WIDTH = 8; ... parameter RD_PORTS = 1; ... parameter WR_PORTS = 1; ...
//     input [RD_PORTS-1:0] RD_CLK; ... output reg [RD_PORTS*WIDTH-1:0] RD_DATA; ...
//     generate for (i = 0; i < WIDTH; i=i+1) begin:slice
//       \$__mem_4x1_generator #(.ABITS(ABITS), .SIZE(SIZE)) bit_slice (...);
//     end endgenerate
//   endmodule
//   module \$__mem_4x1_generator (CLK, RD_ADDR, RD_DATA, WR_ADDR, WR_DATA, WR_EN);
//     parameter ABITS = 4; parameter SIZE = 16;
//     generate if (ABITS > 4) begin ... \$__mem_4x1_generator #(...) part_high (...); ...
//     end else begin
//       MEM4X1 _TECHMAP_REPLACE_ (...);   // line 141
//     end endgenerate
//   endmodule
//
// The generator instantiates itself only under a generate condition, which is legal (Sec 27.5). The
// escaped module names are named without the backslash (Sec 5.6.1). MEM4X1 is a cell of the target
// library and is not defined: An instance shall name a module, interface, program or checker that is defined
// (Sec 23.3.2).
// - UnsupportedTypespec for MEM4X1 at line 141.
//
// Source: tests/Yosys/techmap/mem_simple_4x1_map.v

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

class YosysMemSimple4x1MapVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "mem_simple_4x1_map.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysMemSimple4x1MapVTest, ReportsUnsupportedTypespec) {
  // line 141: MEM4X1 _TECHMAP_REPLACE_ (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("MEM4X1"), 141, 5), nullptr)
      << "MEM4X1 at line 141";
}

TEST_F(YosysMemSimple4x1MapVTest, AllModulesAreDefined) {
  // module \$mem (line 2), module \$__mem_4x1_generator (line 97).
  for (std::string_view name : {"$mem", "$__mem_4x1_generator"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysMemSimple4x1MapVTest, MemIsTheOnlyTopLevelModule) {
  // $mem is instantiated nowhere; the generator is instantiated in $mem (Sec 23.3.1).
  const hldb::Module *const mem = getModule("$mem");
  ASSERT_NE(mem, nullptr);
  EXPECT_TRUE(isTopLevel(mem));
  const hldb::Module *const generator = getModule("$__mem_4x1_generator");
  ASSERT_NE(generator, nullptr);
  EXPECT_FALSE(isTopLevel(generator));
}

TEST_F(YosysMemSimple4x1MapVTest, ParametersOfMem) {
  // lines 3-15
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
    EXPECT_FALSE(parameter->getLocalParam()) << e.m_name;
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << e.m_name;
  }
}

TEST_F(YosysMemSimple4x1MapVTest, PortsOfMem) {
  // line 2 and lines 19-27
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
  ASSERT_EQ(module->getPorts()->size(), 8u);
  for (size_t i = 0; i < 8u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "port " << i;
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << expected[i].m_name;
  }
}

TEST_F(YosysMemSimple4x1MapVTest, RdDataIsAVariable) {
  // line 22: output reg [RD_PORTS*WIDTH-1:0] RD_DATA;
  const hldb::Module *const mem = getModule("$mem");
  ASSERT_NE(mem, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("RD_DATA", mem->getVariables()), nullptr)
      << "variable 'RD_DATA' not found";
}

TEST_F(YosysMemSimple4x1MapVTest, ParametersOfTheGenerator) {
  // lines 98-99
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
    EXPECT_FALSE(parameter->getLocalParam()) << e.m_name;
    const hldb::Constant *const value = parameter->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.m_name << " has no constant default";
    EXPECT_EQ(value->getDecompile(), e.m_value) << e.m_name;
  }
}

TEST_F(YosysMemSimple4x1MapVTest, PortsOfTheGenerator) {
  // line 97 and lines 101-103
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
  ASSERT_EQ(module->getPorts()->size(), 6u);
  for (size_t i = 0; i < 6u; ++i) {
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
