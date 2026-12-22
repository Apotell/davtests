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

// The openMSP430 core with its testbench, each file its own compilation unit (-fileunit;
// IEEE 1800-2023 Sec 3.12.1).
//
// Every module includes rtl/openMSP430_defines.v, which starts by including rtl/openMSP430_undefines.v
// (line 46) to clear its macros before defining them. Six of its `undef directives are unconditional
// and come before the macro is defined:
//   `undef PMEM_CUSTOM_AWIDTH   // rtl/openMSP430_undefines.v line 249
//   ...
//   `undef PER_CUSTOM_SIZE      // line 254
// Undefining a macro that is not defined may issue a warning (Sec 22.5.2):
// - PpUndefUnkownMacro (warning) for each of the six macros.
//
// sim/bench.v: openMSP430 UUT (...);   // line 60
//
// Source: tests/YosysBigSim/openmsp430/rtl/*.v, tests/YosysBigSim/openmsp430/sim/bench.v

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

class YosysBigSimOpenMspTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysBigSimOpenMsp.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysBigSimOpenMspTest, ReportsPpUndefUnkownMacro) {
  // rtl/openMSP430_undefines.v lines 249-254
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"PMEM_CUSTOM_AWIDTH", 249, 8}, {"PMEM_CUSTOM_SIZE", 250, 8},  {"DMEM_CUSTOM_AWIDTH", 251, 8},
      {"DMEM_CUSTOM_SIZE", 252, 8},   {"PER_CUSTOM_AWIDTH", 253, 8}, {"PER_CUSTOM_SIZE", 254, 8},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, e.m_name, e.m_line, e.m_column), nullptr)
        << e.m_name << " at line " << e.m_line;
  }
}

TEST_F(YosysBigSimOpenMspTest, AllModulesAreDefined) {
  // the modules of the files compiled, and the testbench of sim/bench.v.
  for (std::string_view name :
       {"openMSP430", "omsp_clock_module", "omsp_dbg", "omsp_execution_unit", "omsp_frontend", "omsp_mem_backbone",
        "omsp_multiplier", "omsp_sfr", "omsp_watchdog", "omsp_alu", "omsp_dbg_uart", "omsp_register_file",
        "omsp_sync_cell", "omsp_sync_reset", "testbench"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysBigSimOpenMspTest, TestbenchInstantiatesTheCore) {
  // sim/bench.v line 60: openMSP430 UUT (...);
  const hldb::Module *const module = getModule("testbench");
  ASSERT_NE(module, nullptr) << "module 'testbench' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"UUT", "openMSP430"},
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

TEST_F(YosysBigSimOpenMspTest, CoreSubmodules) {
  // rtl/openMSP430.v: the core instantiates its units.
  const hldb::Module *const module = getModule("openMSP430");
  ASSERT_NE(module, nullptr) << "module 'openMSP430' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"clock_module_0", "omsp_clock_module"},
      {"frontend_0", "omsp_frontend"},
      {"execution_unit_0", "omsp_execution_unit"},
      {"mem_backbone_0", "omsp_mem_backbone"},
      {"sfr_0", "omsp_sfr"},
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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
