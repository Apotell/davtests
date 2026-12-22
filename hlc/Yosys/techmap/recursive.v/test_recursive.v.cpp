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

// Instances of a module that is not defined (IEEE 1800-2023 Sec 23.3.2):
//
//   module top;
//     sub s0();   // line 2
//     foo f0();
//   endmodule
//   module foo;
//     sub s0();   // line 7
//   endmodule
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2). sub is defined by the
// techmap file of the test suite, not compiled with this test:
// - UnsupportedTypespec for sub at lines 2 and 7.
//
// Source: tests/Yosys/techmap/recursive.v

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

class YosysRecursiveVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "recursive.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysRecursiveVTest, ReportsUnsupportedTypespec) {
  // lines 2 and 7: sub s0();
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
        << e.m_name << " at line " << e.m_line;
  }
}

TEST_F(YosysRecursiveVTest, TopInstantiatesFoo) {
  // line 3: foo f0();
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
    EXPECT_EQ(type->getDefName(), e.m_defName) << e.m_instance;
    EXPECT_NE(type->getModule(), nullptr) << "the type of '" << e.m_instance << "' names no definition";
  }
}

TEST_F(YosysRecursiveVTest, TopIsTheTopLevelModule) {
  // top is instantiated nowhere, foo is instantiated in top (Sec 23.3.1).
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(isTopLevel(top));
  const hldb::Module *const foo = getModule("foo");
  ASSERT_NE(foo, nullptr);
  EXPECT_FALSE(isTopLevel(foo));
}

TEST_F(YosysRecursiveVTest, InstancesOfSub) {
  // The two instances s0 of the undefined module sub.
  for (std::string_view name : {"top", "foo"}) {
    const hldb::Module *const module = getModule(name);
    ASSERT_NE(module, nullptr) << "module '" << name << "' not found";
    const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("s0", module->getRefInstances());
    ASSERT_NE(instance, nullptr) << "instance 's0' not found in " << name;
    const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
    ASSERT_NE(type, nullptr) << name;
    EXPECT_EQ(type->getName(), std::string_view("sub")) << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
