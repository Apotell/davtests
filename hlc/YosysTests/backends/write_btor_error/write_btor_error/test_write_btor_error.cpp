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

// Tests for tests/YosysTests/backends/write_btor_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: three definitions of top with a dual-port RAM, and a module top2.
// Source under test: tests/YosysTests/backends/common.v (58 lines),
// tests/YosysTests/backends/write_btor_error/top.v (52 lines),
// tests/YosysTests/backends/write_btor_error/top2.v (52 lines),
// tests/YosysTests/backends/write_btor_error/top3.v (105 lines); the lines checked are quoted with each test.
// Checked:
//   - 3.13: top2.v and top3.v line 1, 'module top' -- top is also defined in top.v: CompMultiplyDefinedDesignUnit
//   - 23.2.2, 6.5: the ports of top2 (top3.v lines 54-60): data_a to clk are nets, q_a and q_b 8-bit variables
//   - 9.2: top2 has an initial and two always procedures
//   - common.v: the checker modules assert_equal, assert_dff, assert_tri, assert_Z, assert_comb take inputs and
//     hold one always procedure
// Not checked:
//   - The contents of top: its definitions differ, and which one applies is not defined once it is defined more
//     than once

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsWriteBtorErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_btor_error.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  // The connection of instance 'instance' to the port named 'formal' (a connection by name).
  static const hldb::NamedArgument *getArgument(const hldb::RefInstance *instance, std::string_view formal) {
    if (instance->getArguments() == nullptr) return nullptr;
    for (const hldb::NamedArgument *const argument : *instance->getArguments()) {
      const hldb::RefObj *const low = argument->getLowConn<hldb::RefObj>();
      if ((low != nullptr) && (low->getName() == formal)) return argument;
    }
    return nullptr;
  }
};

// 3.13: top2.v and top3.v line 1, 'module top' -- top is also defined in top.v.
TEST_F(YosysTestsWriteBtorErrorTest, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "3.13: the module top is defined more than once";
}

// 23.2.2: top3.v lines 54-60, 'module top2 (input [7:0] data_a, data_b, input [6:1] addr_a, addr_b,
// input we_a, we_b, re_a, re_b, clk, output reg [7:0] q_a, q_b);'
TEST_F(YosysTestsWriteBtorErrorTest, Top2Ports) {
  const hldb::Module *const module = getModule("top2");
  ASSERT_NE(module, nullptr) << "module 'top2' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"data_a", vpiInput}, {"data_b", vpiInput}, {"addr_a", vpiInput}, {"addr_b", vpiInput},
      {"we_a", vpiInput},   {"we_b", vpiInput},   {"re_a", vpiInput},   {"re_b", vpiInput},
      {"clk", vpiInput},    {"q_a", vpiOutput},   {"q_b", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 11u) << "23.2.2: 11 ports";
  for (size_t i = 0; i < 11u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " in the list of ports";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2: the direction of " << expected[i].m_name;
  }
}

// 6.5, 23.2.2.3: top3.v lines 56-59 -- inputs without a data type are nets, 'output reg' ports
// variables.
TEST_F(YosysTestsWriteBtorErrorTest, Top2Declarations) {
  const hldb::Module *const module = getModule("top2");
  ASSERT_NE(module, nullptr) << "module 'top2' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_a", module->getVariables()), nullptr)
        << "6.5: data_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("data_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'data_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: data_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("data_b", module->getVariables()), nullptr)
        << "6.5: data_b is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_a", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_a' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_a is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_a", module->getVariables()), nullptr)
        << "6.5: addr_a is a net, not a variable";
  }
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("addr_b", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'addr_b' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 6u) << "6.9.1: addr_b is 6 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("addr_b", module->getVariables()), nullptr)
        << "6.5: addr_b is a net, not a variable";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_a", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_a' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_a is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_a", module->getNets()), nullptr) << "6.5: q_a is a variable, not a net";
  }
  {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>("q_b", module->getVariables());
    ASSERT_NE(variable, nullptr) << "variable 'q_b' not found";
    EXPECT_EQ(hldb::getBitWidth(variable).value_or(0), 8u) << "6.9.1: q_b is 8 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Net>("q_b", module->getNets()), nullptr) << "6.5: q_b is a variable, not a net";
  }
}

// 9.2.1, 9.2.2: top3.v lines 64-103, 'initial begin ... end' and two 'always @ (posedge clk)'.
TEST_F(YosysTestsWriteBtorErrorTest, Top2Procedures) {
  struct Expected {
    std::string_view m_module;
    size_t m_initials;
    size_t m_always;
  };
  const Expected expected[] = {
      {"top2", 1, 2},
  };
  for (const Expected &e : expected) {
    const hldb::Module *const module = getModule(e.m_module);
    ASSERT_NE(module, nullptr) << "23.2: module '" << e.m_module << "' not found";
    size_t initials = 0;
    size_t always = 0;
    if (module->getProcesses() != nullptr) {
      for (const hldb::Process *const process : *module->getProcesses()) {
        if (process->getAnyType() == hldb::AnyType::Initial) ++initials;
        if (process->getAnyType() == hldb::AnyType::Always) ++always;
      }
    }
    EXPECT_EQ(initials, e.m_initials) << "9.2.1: the initial procedures of " << e.m_module;
    EXPECT_EQ(always, e.m_always) << "9.2.2: the always procedures of " << e.m_module;
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always procedure.
TEST_F(YosysTestsWriteBtorErrorTest, CheckerModules) {
  {
    // module assert_equal(input clk, input test, input pat);
    const hldb::Module *const module = getModule("assert_equal");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_equal' not found";
    const std::string_view names[] = {"clk", "test", "pat"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_equal has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_equal has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_equal";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_equal is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_equal has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_equal has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_equal is an always procedure";
  }
  {
    // module assert_dff(input clk, input test, input pat);
    const hldb::Module *const module = getModule("assert_dff");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_dff' not found";
    const std::string_view names[] = {"clk", "test", "pat"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_dff has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_dff has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_dff";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_dff is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_dff has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_dff has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_dff is an always procedure";
  }
  {
    // module assert_tri(input en, input A, input B);
    const hldb::Module *const module = getModule("assert_tri");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_tri' not found";
    const std::string_view names[] = {"en", "A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_tri has no port";
    ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: assert_tri has 3 ports";
    for (size_t i = 0; i < 3u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_tri";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_tri is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_tri has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_tri has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_tri is an always procedure";
  }
  {
    // module assert_Z(input clk, input A);
    const hldb::Module *const module = getModule("assert_Z");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_Z' not found";
    const std::string_view names[] = {"clk", "A"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_Z has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_Z has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_Z";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_Z is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_Z has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_Z has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_Z is an always procedure";
  }
  {
    // module assert_comb(input A, input B);
    const hldb::Module *const module = getModule("assert_comb");
    ASSERT_NE(module, nullptr) << "23.2: module 'assert_comb' not found";
    const std::string_view names[] = {"A", "B"};
    ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: assert_comb has no port";
    ASSERT_EQ(module->getPorts()->size(), 2u) << "23.2.2: assert_comb has 2 ports";
    for (size_t i = 0; i < 2u; ++i) {
      const hldb::Port *const port = module->getPorts()->at(i);
      EXPECT_EQ(port->getName(), names[i]) << "23.2.2: port " << i << " of assert_comb";
      EXPECT_EQ(port->getDirection(), vpiInput) << "23.2.2: " << names[i] << " of assert_comb is an input";
    }
    ASSERT_NE(module->getProcesses(), nullptr) << "9.2.2: assert_comb has no procedure";
    ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.2: assert_comb has one procedure";
    EXPECT_EQ(module->getProcesses()->at(0)->getAnyType(), hldb::AnyType::Always)
        << "9.2.2: the procedure of assert_comb is an always procedure";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
