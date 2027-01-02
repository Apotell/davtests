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

// IEEE 1800-2023 Sec 27.2: "A generate block may not contain ... specparam declarations". Line
// 26, 'specparam d = 1;', is inside generate block g.
// Source: tests/Google/chapter-27/27.2--gen_block_specparam_err.sv
//
// Suite GenItemModuleItemErrTest, compiling 27.3--gen_item_module_item_err.hlc:
// IEEE 1800-2023 Sec 27.3, footnote 35 of Syntax 27-1: "Within a module_declaration, except when
// also within an interface_declaration, it shall only be legal for a generate_item to be a
// module_or_generate_item." A timeunits_declaration and a module_declaration are module items
// (non_port_module_item, A.1.4) but not module_or_generate_items, so neither may appear in a
// generate block: the timeunit declaration on line 25 (if-generate block of m_tu) and the nested
// module declaration on line 31 (loop generate block of m_nested) do not follow the grammar.
// Source: tests/Google/chapter-27/27.3--gen_item_module_item_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenBlockSpecparamErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_block_specparam_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The index-th generate construct written directly in module 'name' (in textual order).
  template <typename T>
  static const T *genStmt(std::string_view name, size_t index) {
    const hldb::Module *const m = getModule(name);
    if ((m == nullptr) || (m->getGenStmts() == nullptr) || (index >= m->getGenStmts()->size())) return nullptr;
    return any_cast<T>(m->getGenStmts()->at(index));
  }

  // True if an error-or-worse event has an argument on 'line'.
  static bool hasErrorOnLine(uint32_t line) {
    for (const hldb::Event &e : m_session->getEventListener()->getEvents()) {
      const hldb::EventDefinition *const def = e.getDefinition();
      if ((def == nullptr) || (def->m_severity > hldb::EventSeverity::Error)) continue;
      for (const hldb::EventArg &arg : e.getArguments()) {
        if (arg.m_line == line) return true;
      }
    }
    return false;
  }
};

TEST_F(GenBlockSpecparamErrTest, ReportsError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(26)) << "27.2: a specparam in a generate block is illegal (line 26)";
}

TEST_F(GenBlockSpecparamErrTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 24u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 28u) << "module m ... endmodule";

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getStartLine(), 25u) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getEndLine(), 27u) << "if (1) begin : g ... end";

  ASSERT_NE(gi->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(gi->getStmt<hldb::GenBlock>()->getName(), std::string_view("g"));
}

class GenItemModuleItemErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.3--gen_item_module_item_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(GenItemModuleItemErrTest, TimeunitInGenerateBlock) {
  // timeunit 1ns; inside begin : g ... end
  EXPECT_NE(findEvent(EventType::ParseError, 25, 4), nullptr);
}

TEST_F(GenItemModuleItemErrTest, NestedModuleInLoopGenerateBlock) {
  // module inner; endmodule inside the loop generate block g
  EXPECT_NE(findEvent(EventType::ParseError, 31, 4), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
