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

// An instance of a module defined in another file (IEEE 1800-2023 Sec 23.3.2):
//
//   module top;
//     Example example();   // line 2
//   endmodule
//
// The definition is in basic/multipack.sv, compiled with this test: module names are global (Sec 3.13),
// so the instance resolves to that definition (Sec 23.3.2).
//
// Source: tests/Zachjs/basic/multipack_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/ref_instance.h>

#include <gtest/gtest.h>

namespace hlc {

class MultipackTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "multipack_tb_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(MultipackTbVTest, InstanceOfModule) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  ASSERT_NE(top->getRefInstances(), nullptr);
  EXPECT_EQ(top->getRefInstances()->size(), 1u);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("example", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'example' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr);
  ASSERT_NE(type->getModule(), nullptr) << "Example";
  EXPECT_EQ(type->getModule()->getDefName(), std::string_view("Example"));
  EXPECT_TRUE((instance->getArguments() == nullptr) || instance->getArguments()->empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
