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

// Tests for tests/YosysTestSuite/techmap/recursive.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: instances of a module that is not defined in this compilation.
// Checked:
//   - 'sub s0();' (lines 2 and 7) names a module that is defined nowhere in the compilation, which is an error
//     (23.3.2): UnsupportedTypespec, at sub
//   - 'foo f0();' (line 3) is an instance of the module foo
//   - top is instantiated nowhere, so it is a top-level module; foo is instantiated in top (23.3.1)
//   - Both instances s0 name sub
// Not checked:
//   - The module sub, which the techmap file of the test suite defines, not compiled here
//
// Source under test (line numbers match the .v file):
//    1  module top;
//    2  sub s0();
//    3  foo f0();
//    4  endmodule
//    5
//    6  module foo;
//    7  sub s0();
//    8  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/unsupported_typespec.h>

namespace hlc {

class YosysTestSuiteRecursiveVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "recursive.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 23.3.2: lines 2 and 7, 'sub s0();' -- sub is not defined in this compilation.
TEST_F(YosysTestSuiteRecursiveVTest, ReportsUnsupportedTypespec) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"sub", 2, 1},
      {"sub", 7, 1},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, e.m_name, e.m_line, e.m_column), nullptr)
        << "23.3.2: the module " << e.m_name << " instantiated at line " << e.m_line << " is not defined";
  }
}

// 23.3.2: line 3, 'foo f0();'
TEST_F(YosysTestSuiteRecursiveVTest, TopInstantiatesFoo) {
  const hldb::Module *const module = getModule("top");
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  struct Expected {
    std::string_view m_instance;
    std::string_view m_defName;
  };
  const Expected expected[] = {
      {"f0", "foo"},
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

// 23.3.1: top is instantiated nowhere, foo is instantiated in top.
TEST_F(YosysTestSuiteRecursiveVTest, TopIsTheTopLevelModule) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  EXPECT_TRUE(isTopLevel(top)) << "23.3.1: top is instantiated nowhere, so it is a top-level module";
  const hldb::Module *const foo = getModule("foo");
  ASSERT_NE(foo, nullptr) << "module 'foo' not found";
  EXPECT_FALSE(isTopLevel(foo)) << "23.3.1: foo is instantiated in top";
}

// 23.3.2: lines 2 and 7, the two instances s0 of the undefined module sub.
TEST_F(YosysTestSuiteRecursiveVTest, InstancesOfSub) {
  for (std::string_view name : {"top", "foo"}) {
    const hldb::Module *const module = getModule(name);
    ASSERT_NE(module, nullptr) << "module '" << name << "' not found";
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("s0", module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 's0' not found in " << name;
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << name;
    EXPECT_EQ(type->getName(), std::string_view("sub")) << "23.3.2: s0 of " << name << " is an instance of sub";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
