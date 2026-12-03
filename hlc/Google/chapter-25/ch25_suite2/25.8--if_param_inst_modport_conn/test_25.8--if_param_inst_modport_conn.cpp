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

// IEEE 1800-2023 Sec 25.8 (memW(wide_intf.target) example): wide_intf overrides DWIDTH (line 32)
// and memW is connected to its modport target (line 33).
// Source: tests/Google/chapter-25/ch25_suite2/25.8--if_param_inst_modport_conn.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class IfParamInstModportConnTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_param_inst_modport_conn.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Line 33: 'memMod memW(wide_intf.target);' connects port a to modport target of simple_bus.
TEST_F(IfParamInstModportConnTest, ConnectionBindsToModport) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const memW = hldb::findByName<hldb::RefInstance>("memW", top->getRefInstances());
  ASSERT_NE(memW, nullptr) << "instance memW";
  ASSERT_NE(memW->getArguments(), nullptr);
  ASSERT_EQ(memW->getArguments()->size(), 1u);
  const hldb::RefObj *const conn = memW->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  ASSERT_NE(conn, nullptr) << "wide_intf.target";
  const hldb::Modport *const mp = any_cast<hldb::Modport>(conn->getActual());
  ASSERT_NE(mp, nullptr) << "wide_intf.target should bind to a modport";
  EXPECT_EQ(mp->getName(), std::string_view("target"));
  const hldb::Interface *const ifc = any_cast<hldb::Interface>(mp->getParent());
  ASSERT_NE(ifc, nullptr);
  EXPECT_EQ(ifc->getDefName(), std::string_view("simple_bus"));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfParamInstModportConnTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
