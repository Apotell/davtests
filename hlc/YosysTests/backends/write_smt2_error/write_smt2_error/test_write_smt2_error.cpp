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

// Tests for tests/YosysTests/backends/write_smt2_error
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a tristate module and a module top instantiating it.
// Source under test: tests/YosysTests/backends/common.v (58 lines),
// tests/YosysTests/backends/write_smt2_error/top.v (37 lines); the lines checked are quoted with each test.
// (top1.v, top2.v and top3.v in the same directory are alternative definitions of tristate and top, each a
// separate input to the original flow, and are not compiled.)
// Checked:
//   - 23.2.2.3: the ports of tristate (non-ANSI style), its net io and its three continuous assignments
//   - 23.2.2.1: the ports of top; 23.3.2.2: u_tri connects tristate by name
//   - common.v: the checker modules assert_equal, assert_dff, assert_tri, assert_Z, assert_comb take inputs and
//     hold one always procedure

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
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestsWriteSmt2ErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_smt2_error.hlc"}); }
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

// 23.2.2.3: top.v lines 1-6, 'module tristate (en, i, o); input en; input i; output [1:0] o; wire [1:0] io;'
// and lines 8-13 (BUG is not defined), three continuous assignments.
TEST_F(YosysTestsWriteSmt2ErrorTest, TristatePorts) {
  const hldb::Module *const module = getModule("tristate");
  ASSERT_NE(module, nullptr) << "23.2: module 'tristate' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
    uint64_t m_width;
  };
  const Expected expected[] = {
      {"en", vpiInput, 1},
      {"i", vpiInput, 1},
      {"o", vpiOutput, 2},
  };
  ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: tristate has no port";
  ASSERT_EQ(module->getPorts()->size(), 3u) << "23.2.2: tristate has 3 ports";
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " of tristate";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2.3: the direction of " << expected[i].m_name;
    // 23.2.2.3: a port declared without a net or variable type is a net of the default net type.
    const hldb::Net *const net = hldb::findByName<hldb::Net>(expected[i].m_name, module->getNets());
    ASSERT_NE(net, nullptr) << "23.2.2.3: " << expected[i].m_name << " is a net";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), expected[i].m_width) << "6.9.1: the width of " << expected[i].m_name;
  }
  const hldb::Net *const io = hldb::findByName<hldb::Net>("io", module->getNets());
  ASSERT_NE(io, nullptr) << "6.7: net 'io' not found";
  EXPECT_EQ(hldb::getBitWidth(io).value_or(0), 2u) << "6.9.1: io is 2 bits wide";
  ASSERT_NE(module->getContAssigns(), nullptr) << "10.3: tristate has no continuous assignment";
  EXPECT_EQ(module->getContAssigns()->size(), 3u) << "10.3: tristate has three continuous assignments";
}

// 23.2.2.1, 23.3.2.2: top.v lines 24-35, 'module top ( input en, input a, inout [1:0] b, output [1:0] c );
// tristate u_tri ( .en (en ), .i (a ), .o (c ) );'
TEST_F(YosysTestsWriteSmt2ErrorTest, TopPortsAndInstance) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "23.2: module 'top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"en", vpiInput},
      {"a", vpiInput},
      {"b", vpiInout},
      {"c", vpiOutput},
  };
  ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: top has no port";
  ASSERT_EQ(module->getPorts()->size(), 4u) << "23.2.2: top has 4 ports";
  for (size_t i = 0; i < 4u; ++i) {
    const hldb::Port *const port = module->getPorts()->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "23.2.2: port " << i << " of top";
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "23.2.2.1: the direction of " << expected[i].m_name;
  }
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("u_tri", module->getRefInstances());
  ASSERT_NE(instance, nullptr) << "23.3.2: instance 'u_tri' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "23.3.2: the type of 'u_tri' is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("tristate")) << "23.3.2: u_tri is an instance of tristate";
  EXPECT_EQ(type->getModule(), getModule("tristate")) << "23.3.2: u_tri binds to the definition of tristate";
  ASSERT_NE(instance->getArguments(), nullptr) << "23.3.2: u_tri has no connection";
  ASSERT_EQ(instance->getArguments()->size(), 3u) << "23.3.2.2: 3 connections by name";
  struct Connection {
    std::string_view m_formal;
    std::string_view m_actual;
  };
  const Connection connections[] = {{"en", "en"}, {"i", "a"}, {"o", "c"}};
  for (const Connection &c : connections) {
    const hldb::NamedArgument *const argument = getArgument(instance, c.m_formal);
    ASSERT_NE(argument, nullptr) << "23.3.2.2: ." << c.m_formal << " is not connected";
    EXPECT_TRUE(argument->getConnByName()) << "23.3.2.2: ." << c.m_formal << " is a connection by name";
    const hldb::Net *const expectedNet = hldb::findByName<hldb::Net>(c.m_actual, module->getNets());
    ASSERT_NE(expectedNet, nullptr) << "23.2.2.1: net '" << c.m_actual << "' not found";
    EXPECT_EQ(hldb::getActual<hldb::Net>(argument->getHighConn()), expectedNet)
        << "23.3.2.2: ." << c.m_formal << " connects the net " << c.m_actual;
  }
}

// 23.2.2, 9.2.2: common.v -- each checker module takes inputs and holds one always procedure.
TEST_F(YosysTestsWriteSmt2ErrorTest, CheckerModules) {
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
