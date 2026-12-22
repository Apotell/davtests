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

// Tests for tests/YosysTestSuite/techmap/recursive_map.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: a module that instantiates itself unconditionally.
// Checked:
//   - 'sub _TECHMAP_REPLACE_ ();' (line 2): with no generate condition to stop it, the self-instantiation makes
//     the hierarchy infinite. 27.5 allows a module to instantiate itself only through a generate construct whose
//     parameters make the recursion terminate, 'resulting in a legitimate model hierarchy'; this one never
//     terminates: ElabInstantiationLoop, at sub
//   - sub, being instantiated, is not a top-level module (23.3.1, 27.5), so the design has none, while 23.3.1
//     requires 'A design shall contain at least one top-level module': ElabNoTopLevelModule (no name)
//   - 'bar f0();' (line 3) names a module that is defined nowhere, which is an error (23.3.2):
//     UnsupportedTypespec, at bar
//   - _TECHMAP_REPLACE_ is an instance of sub itself
//
// Source under test (line numbers match the .v file):
//    1  module sub;
//    2      sub _TECHMAP_REPLACE_ ();
//    3      bar f0();
//    4  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/ref_instance.h>

namespace hlc {

class YosysTestSuiteRecursiveMapVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "recursive_map.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 27.5: line 2, 'sub _TECHMAP_REPLACE_ ();' -- sub instantiates itself with no generate condition, so the
// recursion cannot terminate and the hierarchy is infinite, not a legitimate model hierarchy.
TEST_F(YosysTestSuiteRecursiveMapVTest, ReportsElabInstantiationLoop) {
  EXPECT_NE(findEvent(EventType::ElabInstantiationLoop, std::string_view("sub"), 2, 9), nullptr)
      << "sub instantiates itself unconditionally, an infinite hierarchy";
}

// 23.3.1: the only module is instantiated (by itself), so no module is a top-level module, and 'A design shall
// contain at least one top-level module' is violated.
TEST_F(YosysTestSuiteRecursiveMapVTest, ReportsElabNoTopLevelModule) {
  EXPECT_NE(findEvent(EventType::ElabNoTopLevelModule), nullptr) << "23.3.1: sub is instantiated, so there is no top";
  EXPECT_EQ(getTopLevelCount(), 0u) << "23.3.1: no module is instantiated nowhere";
}

// 23.3.2: line 3, 'bar f0();' -- bar is defined nowhere.
TEST_F(YosysTestSuiteRecursiveMapVTest, ReportsUnsupportedTypespec) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bar"), 3, 5), nullptr)
      << "23.3.2: the module bar instantiated at line 3 is not defined";
}

// 23.3.2: line 2, _TECHMAP_REPLACE_ is an instance of sub.
TEST_F(YosysTestSuiteRecursiveMapVTest, SubInstantiatesItself) {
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
    EXPECT_EQ(type->getDefName(), e.m_defName) << "23.3.2: " << e.m_instance << " is an instance of " << e.m_defName;
    EXPECT_NE(type->getModule(), nullptr) << "23.3.2: the module " << e.m_defName << " is defined in the file";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
