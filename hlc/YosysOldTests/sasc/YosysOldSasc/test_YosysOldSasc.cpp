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

// Tests for tests/YosysOldTests/sasc/rtl/*.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a serial controller, each file its own compilation unit (-fileunit, 3.12.1). Source under test:
// tests/YosysOldTests/sasc/rtl/*.v; the lines checked are quoted with each test. cache/synth.v, the netlist synthesized
// from the same RTL, is not compiled: it defines sasc_fifo4 and sasc_top again, and a definition name shall not be
// defined twice (3.13). Checked:
//   - The modules sasc_brg, sasc_fifo4 and sasc_top are defined
//   - The ports of sasc_top, in declaration order, with their directions
//   - sasc_top instantiates sasc_fifo4 twice, as tx_fifo and rx_fifo, bound to the definition of sasc_fifo4
// Not checked:
//   - The bodies of the modules beyond the above

#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/vpi_user.h>

#include <iterator>

namespace hlc {

class YosysOldSascTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysOldSasc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 23.2: the modules of rtl/.
TEST_F(YosysOldSascTest, AllModulesAreDefined) {
  for (std::string_view name : {"sasc_brg", "sasc_fifo4", "sasc_top"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 23.2.2.1: 'module sasc_top(clk, rst, rxd_i, txd_o, cts_i, rts_o, sio_ce, sio_ce_x4, din_i, dout_o, re_i, we_i,
// full_o, empty_o);' with 'input clk; ... output full_o, empty_o;'. The port list sets the order.
TEST_F(YosysOldSascTest, TopPorts) {
  const hldb::Module *const module = getModule("sasc_top");
  ASSERT_NE(module, nullptr) << "module 'sasc_top' not found";
  struct Expected {
    std::string_view m_name;
    int32_t m_direction;
  };
  const Expected expected[] = {
      {"clk", vpiInput},     {"rst", vpiInput},       {"rxd_i", vpiInput},  {"txd_o", vpiOutput},
      {"cts_i", vpiInput},   {"rts_o", vpiOutput},    {"sio_ce", vpiInput}, {"sio_ce_x4", vpiInput},
      {"din_i", vpiInput},   {"dout_o", vpiOutput},   {"re_i", vpiInput},   {"we_i", vpiInput},
      {"full_o", vpiOutput}, {"empty_o", vpiOutput},
  };
  const auto *const ports = module->getPorts();
  ASSERT_NE(ports, nullptr) << "sasc_top has no ports";
  ASSERT_EQ(ports->size(), std::size(expected));
  for (size_t i = 0; i < std::size(expected); ++i) {
    const hldb::Port *const port = ports->at(i);
    EXPECT_EQ(port->getName(), expected[i].m_name) << "port #" << i;
    EXPECT_EQ(port->getDirection(), expected[i].m_direction) << "port '" << expected[i].m_name << "'";
  }
}

// 23.3.2: 'sasc_fifo4 tx_fifo (...);' and 'sasc_fifo4 rx_fifo (...);'
TEST_F(YosysOldSascTest, TopInstantiatesTheFifos) {
  const hldb::Module *const module = getModule("sasc_top");
  ASSERT_NE(module, nullptr) << "module 'sasc_top' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"tx_fifo", "sasc_fifo4"},
      {"rx_fifo", "sasc_fifo4"},
  };
  for (const Expected &e : expected) {
    const hldb::RefInstance *const instance =
        hldb::findByName<hldb::RefInstance>(e.m_instance, module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance '" << e.m_instance << "' not found";
    const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
    ASSERT_NE(type, nullptr) << "the type of '" << e.m_instance << "' is not a module";
    EXPECT_EQ(type->getDefName(), e.m_defName) << "23.3.2: " << e.m_instance << " is an instance of " << e.m_defName;
    EXPECT_EQ(type->getModule(), getModule(e.m_defName))
        << "23.3.2: " << e.m_instance << " binds to the definition of " << e.m_defName;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
