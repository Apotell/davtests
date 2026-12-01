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
// IEEE 1800-2023 Sec 23.2.2.3, "For subsequent ports in an ANSI style port list: ... If the direction
// is omitted, it shall be inherited from the previous port." In m, data (line 18) is an input; with no
// port kind given, an input port is a net (here of type int). In m2, data (line 22) is an input
// variable (var). Only the first port can lack a direction: a in m3 (line 25, col 17) defaults to
// inout and is warned about.
// Arguments: inherited_direction.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class InheritedDirectionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "inherited_direction.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Port *findPort(std::string_view module, std::string_view port) {
    const hldb::Module *const m = hldb::findByDefName<hldb::Module>(module, m_design->getAllModules());
    return (m != nullptr) ? hldb::findByName<hldb::Port>(port, m->getPorts()) : nullptr;
  }
};

TEST_F(InheritedDirectionTest, DataTypeOnlyPortInheritsInput) {
  const hldb::Port *const data = findPort("m", "data");
  ASSERT_NE(data, nullptr);
  EXPECT_EQ(data->getDirection(), vpiInput);
  const hldb::RefObj *const lowConn = data->getLowConn<hldb::RefObj>();
  ASSERT_NE(lowConn, nullptr);
  ASSERT_NE(lowConn->getActual(), nullptr);
  EXPECT_EQ(lowConn->getActual()->getAnyType(), hldb::AnyType::Net);
}

TEST_F(InheritedDirectionTest, VarPortInheritsInput) {
  const hldb::Port *const data = findPort("m2", "data");
  ASSERT_NE(data, nullptr);
  EXPECT_EQ(data->getDirection(), vpiInput);
  const hldb::RefObj *const lowConn = data->getLowConn<hldb::RefObj>();
  ASSERT_NE(lowConn, nullptr);
  ASSERT_NE(lowConn->getActual(), nullptr);
  EXPECT_EQ(lowConn->getActual()->getAnyType(), hldb::AnyType::Variable);
}

TEST_F(InheritedDirectionTest, FirstPortWithoutDirection) {
  EXPECT_NE(findEvent(EventType::CompPortMissingDirection, "a", 25, 17), nullptr);
  const hldb::Port *const a = findPort("m3", "a");
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(a->getDirection(), vpiInout);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}