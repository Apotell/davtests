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

// An instance of an undefined module (IEEE 1800-2023 Sec 23.3.2):
//
//   module top;
//     Example example();   // line 2
//   endmodule
//
// An instance shall name a module, interface, program or checker that is defined (Sec 23.3.2); the
// definition is in a separate file of the test suite, not compiled with this test.
// - UnsupportedTypespec for Example at line 2.
//
// Source: tests/Zachjs/basic/multipack_tb.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_instance.h>
#include <hldb/unsupported_typespec.h>

#include <gtest/gtest.h>

namespace hlc {

class MultipackTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "multipack_tb_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(MultipackTbVTest, ReportsUnsupportedTypespec) {
  // line 2: Example example();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Example"), 2, 5), nullptr)
      << "Example at line 2";
}

TEST_F(MultipackTbVTest, InstanceOfUndefinedModule) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  ASSERT_NE(top->getRefInstances(), nullptr);
  EXPECT_EQ(top->getRefInstances()->size(), 1u);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("example", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'example' not found";
  const hldb::UnsupportedTypespec *const type = hldb::getTypespec<hldb::UnsupportedTypespec>(instance);
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getName(), std::string_view("Example"));
  EXPECT_TRUE((instance->getArguments() == nullptr) || instance->getArguments()->empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
