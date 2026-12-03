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

// IEEE 1800-2023 Sec 25.8 (mem / memW example): one module with a generic interface port is
// connected to the default instance sb_intf (line 33) and to wide_intf with DWIDTH = 16 (line 34).
// Source: tests/Google/chapter-25/ch25_suite2/25.8--if_param_two_widths_generic.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class IfParamTwoWidthsGenericTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_param_two_widths_generic.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Lines 33-34: mem's port a is bound to instance sb_intf, memW's port a to instance wide_intf.
TEST_F(IfParamTwoWidthsGenericTest, EachInstanceBindsItsInterface) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const std::pair<std::string_view, std::string_view> conns[] = {{"mem", "sb_intf"}, {"memW", "wide_intf"}};
  for (const std::pair<std::string_view, std::string_view> &c : conns) {
    const hldb::RefInstance *const ifc = hldb::findByName<hldb::RefInstance>(c.second, top->getRefInstances());
    ASSERT_NE(ifc, nullptr) << c.second;
    const hldb::RefInstance *const inst = hldb::findByName<hldb::RefInstance>(c.first, top->getRefInstances());
    ASSERT_NE(inst, nullptr) << c.first;
    ASSERT_NE(inst->getArguments(), nullptr) << c.first;
    ASSERT_EQ(inst->getArguments()->size(), 1u) << c.first;
    const hldb::RefObj *const conn = inst->getArguments()->at(0)->getHighConn<hldb::RefObj>();
    ASSERT_NE(conn, nullptr) << c.first;
    EXPECT_EQ(conn->getActual(), ifc) << c.first;
  }
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfParamTwoWidthsGenericTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
