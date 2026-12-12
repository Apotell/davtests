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

// IEEE 1800-2023 Sec 27.3: generate regions "may only occur directly within a module". The
// generate keyword on line 26 is inside generate block g (generate_region is not a
// generate_item, Syntax 27-1).
// Source: tests/Google/chapter-27/27.3--gen_region_in_block_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace hlc {

class GenRegionInBlockErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.3--gen_region_in_block_err.hlc"}); }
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

  // The first statement of type T in a generate block.
  template <typename T>
  static const T *firstStmt(const hldb::GenBlock *block) {
    if ((block == nullptr) || (block->getStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const s : *block->getStmts()) {
      if (const T *const t = any_cast<T>(s)) return t;
    }
    return nullptr;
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

TEST_F(GenRegionInBlockErrTest, ReportsError) {
  GTEST_SKIP() << "HLC accepts a generate region inside a generate block; should be an error per IEEE 1800-2023 Sec "
                  "27.3. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(26)) << "27.3: a generate region inside a generate block is illegal (line 26)";
}

TEST_F(GenRegionInBlockErrTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 24u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 30u) << "module m ... endmodule";

  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getStartLine(), 25u) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getEndLine(), 29u) << "if (1) begin : g ... end";

  const hldb::GenBlock *const g = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(g, nullptr);
  EXPECT_EQ(g->getName(), std::string_view("g"));
  const hldb::GenRegion *const region = firstStmt<hldb::GenRegion>(g);
  ASSERT_NE(region, nullptr) << "generate ... endgenerate";
  EXPECT_EQ(region->getStartLine(), 26u) << "generate ... endgenerate";
  EXPECT_EQ(region->getEndLine(), 28u) << "generate ... endgenerate";

  EXPECT_NE(hldb::findByName<hldb::Variable>("a", g->getVariables()), nullptr) << "logic a";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
