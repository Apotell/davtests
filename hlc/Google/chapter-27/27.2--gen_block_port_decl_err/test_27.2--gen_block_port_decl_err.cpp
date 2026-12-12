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

// IEEE 1800-2023 Sec 27.2: "A generate block may not contain port declarations". Line 26, 'input
// logic b;', is a port declaration inside generate block g.
// Source: tests/Google/chapter-27/27.2--gen_block_port_decl_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/module.h>
#include <hldb/port.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenBlockPortDeclErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_block_port_decl_err.hlc"}); }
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

  // Ports of module 'name', in order, with their directions.
  static void expectPorts(std::string_view name, const std::vector<std::pair<std::string_view, int32_t>> &ports) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getPorts(), nullptr) << name;
    ASSERT_EQ(m->getPorts()->size(), ports.size()) << name;
    for (size_t k = 0; k < ports.size(); ++k) {
      const hldb::Port *const p = m->getPorts()->at(k);
      EXPECT_EQ(p->getName(), ports[k].first) << name << " port " << k;
      EXPECT_EQ(p->getDirection(), ports[k].second) << name << " port " << ports[k].first;
    }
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

TEST_F(GenBlockPortDeclErrTest, ReportsError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(26)) << "27.2: a port declaration in a generate block is illegal (line 26)";
}

TEST_F(GenBlockPortDeclErrTest, SourceIsModeled) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 24u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 28u) << "module m ... endmodule";

  expectPorts("m", {{"a", vpiInput}});
  const hldb::GenIf *const gi = genStmt<hldb::GenIf>("m", 0);
  ASSERT_NE(gi, nullptr) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getStartLine(), 25u) << "if (1) begin : g ... end";
  EXPECT_EQ(gi->getEndLine(), 27u) << "if (1) begin : g ... end";

  ASSERT_NE(gi->getStmt<hldb::GenBlock>(), nullptr);
  EXPECT_EQ(gi->getStmt<hldb::GenBlock>()->getName(), std::string_view("g"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
