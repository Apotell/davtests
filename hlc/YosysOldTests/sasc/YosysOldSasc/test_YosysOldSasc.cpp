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

// Tests for tests/YosysOldTests/sasc/cache/synth.v, tests/YosysOldTests/sasc/rtl/*.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a serial controller given both as RTL and as a synthesized netlist, each file its own compilation unit
// (-fileunit, 3.12.1). Source under test: tests/YosysOldTests/sasc/cache/synth.v and rtl/*.v; the lines checked are
// quoted with each test. Checked:
//   - cache/synth.v defines sasc_fifo4 and sasc_top, and rtl/sasc_fifo4.v and rtl/sasc_top.v define them again;
//     definition names are global across compilation units and shall not be defined twice (3.13):
//     CompMultiplyDefinedDesignUnit, at sasc_fifo4 (rtl/sasc_fifo4.v line 63) and sasc_top (rtl/sasc_top.v line
//     73)
//   - The modules sasc_brg, sasc_fifo4 and sasc_top are defined
//   - sasc_top instantiates sasc_fifo4 twice, as tx_fifo and rx_fifo
// Not checked:
//   - The netlist of cache/synth.v beyond its module definitions

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/ref_instance.h>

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

// 3.13: the second definitions, in rtl/.
TEST_F(YosysOldSascTest, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("sasc_fifo4"), 63, 1), nullptr)
      << "3.13: the module sasc_fifo4 is defined twice";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("sasc_top"), 73, 1), nullptr)
      << "3.13: the module sasc_top is defined twice";
}

// 23.2: the modules of rtl/ (and of cache/synth.v).
TEST_F(YosysOldSascTest, AllModulesAreDefined) {
  for (std::string_view name : {"sasc_brg", "sasc_fifo4", "sasc_top"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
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
    EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module " << e.m_defName << " is defined in the file";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
