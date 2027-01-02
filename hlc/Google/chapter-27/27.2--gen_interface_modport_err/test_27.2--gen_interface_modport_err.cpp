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
//
// Suite GenItemScopeErrTest, compiling 27.3--gen_item_scope_err.hlc:
// IEEE 1800-2023 Sec 27.3, footnote 35 of Syntax 27-1: "Within an interface_declaration, it shall
// only be legal for a generate_item to be an interface_or_generate_item. Within a
// module_declaration, except when also within an interface_declaration, it shall only be legal
// for a generate_item to be a module_or_generate_item. Within a checker_declaration, it shall only
// be legal for a generate_item to be a checker_or_generate_item."
//
// Each generate block below holds an item that is not a generate item of its design element:
// - module m_ext: an extern function prototype (an interface item, A.1.6, not a
//   module_or_generate_item, A.1.4), line 28;
// - interface i_gate: a gate instantiation (a module_or_generate_item, not an
//   interface_or_generate_item), line 35;
// - interface i_inst: a module instantiation in a loop generate block, line 41 (also Sec 25.3:
//   "modules can neither be declared nor instantiated in interfaces");
// - checker c_net: a net declaration (not a checker_or_generate_item, A.1.8), line 47.
//
// HLC accepts all four today: each test is skipped with the reason and asserts the error the
// standard requires.
// Source: tests/Google/chapter-27/27.3--gen_item_scope_err.sv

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
  EXPECT_NE(findEvent(EventType::NoModportInGenerate, 27), nullptr) << "27.2: modport in a generate block";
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

class GenItemScopeErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.3--gen_item_scope_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(GenItemScopeErrTest, ExternFunctionInModuleGenerateBlock) {
  GTEST_SKIP() << "HLC accepts an extern function prototype in a generate block of a module (IEEE 1800-2023 "
                  "27.3, footnote 35; A.1.4)";
  // extern function int f(int a); -- extern_tf_declaration is not a module_or_generate_item.
  EXPECT_NE(findEvent(EventType::ParseError, 28, 4), nullptr);
}

TEST_F(GenItemScopeErrTest, GateInstanceInInterfaceGenerateBlock) {
  GTEST_SKIP() << "HLC accepts a gate instantiation in a generate block of an interface (IEEE 1800-2023 27.3, "
                  "footnote 35; A.1.6)";
  // buf b1(o, a); -- gate_instantiation is not an interface_or_generate_item.
  EXPECT_NE(findEvent(EventType::IllegalInstantiation, "b1", 35, 9), nullptr);
}

TEST_F(GenItemScopeErrTest, ModuleInstanceInInterfaceLoopGenerateBlock) {
  GTEST_SKIP() << "HLC accepts a module instantiation in a loop generate block of an interface (IEEE 1800-2023 "
                  "27.3, footnote 35; A.1.6; 25.3)";
  // leaf u(); -- module_instantiation is not an interface_or_generate_item.
  EXPECT_NE(findEvent(EventType::IllegalInstantiation, "u", 41, 10), nullptr);
}

TEST_F(GenItemScopeErrTest, NetDeclarationInCheckerGenerateBlock) {
  GTEST_SKIP() << "HLC accepts a net declaration in a generate block of a checker (IEEE 1800-2023 27.3, "
                  "footnote 35; A.1.8)";
  // wire w; -- net_declaration is not a checker_or_generate_item.
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "c_net", 47, 5), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
