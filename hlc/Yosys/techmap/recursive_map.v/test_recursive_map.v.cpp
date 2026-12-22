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

// A module that instantiates itself unconditionally (IEEE 1800-2023 Sec 23.3.1, Sec 27):
//
//   module sub;
//     sub _TECHMAP_REPLACE_ ();   // line 2
//     bar f0();                   // line 3
//   endmodule
//
// Without a generate condition to stop it, the self-instantiation makes the hierarchy infinite, and sub,
// being instantiated, is not a top-level module (Sec 23.3.1), so the design has none:
// - ElabInstantiationLoop for sub at line 2,
// - ElabNoTopLevelModule (warning).
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2). bar is not defined
// anywhere:
// - UnsupportedTypespec for bar at line 3.
//
// Source: tests/Yosys/techmap/recursive_map.v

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

class YosysRecursiveMapVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "recursive_map.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysRecursiveMapVTest, ReportsElabInstantiationLoop) {
  // line 2: sub _TECHMAP_REPLACE_ ();
  EXPECT_NE(findEvent(EventType::ElabInstantiationLoop, std::string_view("sub"), 2, 9), nullptr) << "sub at line 2";
}

TEST_F(YosysRecursiveMapVTest, ReportsElabNoTopLevelModule) {
  // The only module is instantiated (by itself), so no module is a top-level module.
  EXPECT_NE(findEvent(EventType::ElabNoTopLevelModule), nullptr);
  EXPECT_EQ(getTopLevelCount(), 0u);
}

TEST_F(YosysRecursiveMapVTest, ReportsUnsupportedTypespec) {
  // line 3: bar f0();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bar"), 3, 5), nullptr) << "bar at line 3";
}

TEST_F(YosysRecursiveMapVTest, SubInstantiatesItself) {
  // line 2
  const hldb::Module *const module = getModule("sub");
  ASSERT_NE(module, nullptr) << "module 'sub' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"_TECHMAP_REPLACE_", "sub"},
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
