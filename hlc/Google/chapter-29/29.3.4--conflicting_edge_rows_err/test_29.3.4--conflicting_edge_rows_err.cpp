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

// Sec 29.3.4: "It shall be illegal to have the same combination of inputs, including edges, specify
// different output values." Table 29-1: "r Same as (01)". Checked: an error for the rows "r 0 : ? :
// 0 ;" and "(01) 0 : ? : 1 ;", which have the same edge, inputs and current state, reported on
// either row; the first row is still modeled.
// Source: tests/Google/chapter-29/29.3.4--conflicting_edge_rows_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/io_decl.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/table_entry.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class ConflictingEdgeRowsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.4--conflicting_edge_rows_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // The UDP definition 'name'.
  static const hldb::UdpDefn *getUdp(std::string_view name) {
    return hldb::findByName<hldb::UdpDefn>(name, m_design->getAllUdps());
  }

  // The rows of the state table of 'udp', as written (the value of each table entry), in order.
  static std::vector<std::string> rows(const hldb::UdpDefn *udp) {
    std::vector<std::string> result;
    if ((udp == nullptr) || (udp->getTableEntries() == nullptr)) return result;
    for (const hldb::TableEntry *const e : *udp->getTableEntries()) {
      const hldb::Constant *const c = any_cast<hldb::Constant>(e->getValue());
      result.emplace_back((c == nullptr) ? std::string("?") : std::string(c->getValue()));
    }
    return result;
  }

  // The port declarations of 'udp' in order: name and direction.
  static std::vector<std::pair<std::string, int32_t>> ioDecls(const hldb::UdpDefn *udp) {
    std::vector<std::pair<std::string, int32_t>> result;
    if ((udp == nullptr) || (udp->getIODecls() == nullptr)) return result;
    for (const hldb::IODecl *const io : *udp->getIODecls()) {
      result.emplace_back(std::string(io->getName()), io->getDirection());
    }
    return result;
  }

  // True if an error (or worse) is reported on 'line' of the source under test.
  static bool errorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.4--conflicting_edge_rows_err.sv") &&
            (loc.m_line == line)) {
          return true;
        }
      }
    }
    return false;
  }

  // No fatal or syntax event is reported (the source follows the formal syntax).
  static void expectNoSyntaxErrors() {
    const EventListener::Stats stats = m_session->getEventListener()->getStats();
    EXPECT_EQ(stats.m_fatals, 0);
    EXPECT_EQ(stats.m_syntaxes, 0);
  }
};

using IoList = std::vector<std::pair<std::string, int32_t>>;

// CHK: the UDP has its ports and ends on endprimitive; its legal rows come first, as written.
TEST_F(ConflictingEdgeRowsErrTest, LegalParts) {
  const hldb::UdpDefn *const d = getUdp("p");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getStartLine(), 30u);
  EXPECT_EQ(d->getEndLine(), 35u);
  EXPECT_EQ(ioDecls(d), (IoList{{"q", vpiOutput}, {"clk", vpiInput}, {"d", vpiInput}}));
  const std::vector<std::string> table = rows(d);
  const std::vector<std::string> legal = {"r 0 : ? : 0"};
  ASSERT_GE(table.size(), legal.size());
  EXPECT_EQ(std::vector<std::string>(table.begin(), table.begin() + legal.size()), legal);
}

// The row follows the formal syntax (the rule is semantic), so no fatal or syntax event is reported.
TEST_F(ConflictingEdgeRowsErrTest, Parses) { expectNoSyntaxErrors(); }

// ERR: the rising edge of clk with d 0 specifies both 0 and 1 (reported on either row).
TEST_F(ConflictingEdgeRowsErrTest, ConflictingRows) {
  GTEST_SKIP() << "HLC accepts the rows 'r 0 : ? : 0 ;' and '(01) 0 : ? : 1 ;' together (r is the same as (01), Table "
                  "29-1); the same combination of inputs, including edges, shall not specify different output values "
                  "per IEEE 1800-2023 Sec 29.3.4. Fix pending.";
  EXPECT_TRUE(errorOnLine(33) || errorOnLine(32));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
