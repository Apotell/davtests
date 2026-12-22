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

// A serial controller, given both as RTL and as a synthesized netlist, each file its own compilation
// unit (-fileunit; IEEE 1800-2023 Sec 3.12.1).
//
// cache/synth.v defines sasc_fifo4 and sasc_top, and rtl/sasc_fifo4.v and rtl/sasc_top.v define them
// again. Definition names are global across compilation units and shall not be defined twice
// (Sec 3.13):
// - CompMultiplyDefinedDesignUnit for sasc_fifo4 at rtl/sasc_fifo4.v line 63,
// - CompMultiplyDefinedDesignUnit for sasc_top at rtl/sasc_top.v line 73.
//
// Source: tests/YosysOldTests/sasc/cache/synth.v, tests/YosysOldTests/sasc/rtl/*.v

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

class YosysOldSascTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysOldSasc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysOldSascTest, ReportsCompMultiplyDefinedDesignUnit) {
  // the second definitions, in rtl/
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("sasc_fifo4"), 63, 1), nullptr)
      << "sasc_fifo4 at line 63";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("sasc_top"), 73, 1), nullptr)
      << "sasc_top at line 73";
}

TEST_F(YosysOldSascTest, AllModulesAreDefined) {
  // the modules of rtl/ (and of cache/synth.v).
  for (std::string_view name : {"sasc_brg", "sasc_fifo4", "sasc_top"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysOldSascTest, TopInstantiatesTheFifos) {
  // sasc_fifo4 tx_fifo (...); sasc_fifo4 rx_fifo (...);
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
    EXPECT_EQ(type->getDefName(), e.m_defName) << e.m_instance;
    EXPECT_NE(type->getModule(), nullptr) << "the type of '" << e.m_instance << "' names no definition";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
