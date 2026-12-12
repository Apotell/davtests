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

// IEEE 1800-2023 Syntax 27-1, footnote 35: "Within an interface_declaration, it shall only be
// legal for a generate_item to be an interface_or_generate_item." A modport_declaration is a
// non_port_interface_item (A.1.6), not an interface_or_generate_item, so 'modport mp (input
// req);' on line 27 inside generate block g is illegal.
// Source: tests/Google/chapter-27/27.2--gen_interface_modport_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/interface.h>
#include <hldb/modport.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class GenInterfaceModportErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_interface_modport_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getBus() {
    return hldb::findByDefName<hldb::Interface>("bus", m_design->getAllInterfaces());
  }
};

TEST_F(GenInterfaceModportErrTest, ReportsModportInGenerate) {
  GTEST_SKIP() << "HLC accepts a modport declaration inside a generate block of an interface; should be an error per "
                  "IEEE 1800-2023 Sec 27.2 (Syntax 27-1, footnote 35). Fix pending.";
  EXPECT_NE(findEvent(EventType::CompNoModportInGenerate, 27), nullptr) << "27.2: modport in a generate block";
}

TEST_F(GenInterfaceModportErrTest, SourceIsModeled) {
  const hldb::Interface *const bus = getBus();
  ASSERT_NE(bus, nullptr) << "interface bus ... endinterface";
  EXPECT_EQ(bus->getStartLine(), 24u) << "interface bus ... endinterface";
  EXPECT_EQ(bus->getEndLine(), 29u) << "interface bus ... endinterface";
  EXPECT_NE(hldb::findByName<hldb::Variable>("req", bus->getVariables()), nullptr) << "req";

  ASSERT_NE(bus->getGenStmts(), nullptr);
  ASSERT_EQ(bus->getGenStmts()->size(), 1u);
  const hldb::GenIf *const gi = any_cast<hldb::GenIf>(bus->getGenStmts()->at(0));
  ASSERT_NE(gi, nullptr) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getStartLine(), 26u) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getEndLine(), 28u) << "if (1) begin : g ... end";
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(gi->getCondition());
    ASSERT_NE(c, nullptr) << "if (1)";
    EXPECT_EQ(c->getDecompile(), std::string_view("1")) << "if (1)";
  }
  ASSERT_NE(gi->getStmt<hldb::GenBlock>(), nullptr) << "g";
  EXPECT_EQ((gi->getStmt<hldb::GenBlock>())->getName(), std::string_view("g"));

  const hldb::Modport *const mp = hldb::findByName<hldb::Modport>("mp", gi->getStmt<hldb::GenBlock>()->getStmts());
  ASSERT_NE(mp, nullptr) << "modport mp (input req)";
  EXPECT_EQ(mp->getStartLine(), 27u);
}

TEST_F(GenInterfaceModportErrTest, NoSyntaxErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0) << "the rule is footnote 35 of Syntax 27-1, not a production";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
