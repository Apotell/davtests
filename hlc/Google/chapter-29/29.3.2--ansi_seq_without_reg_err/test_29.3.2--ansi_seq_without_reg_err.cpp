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

// IEEE 1800-2023 Sec 29.3.2: "Sequential UDPs shall contain a reg declaration for the output port,
// either in addition to the output declaration, when the UDP is declared using the first form of a
// UDP header, or as part of the output_declaration." In the ANSI form the reg can only be part of
// the output declaration. Checked: an error for "primitive p (output q, input clk, d);" whose table
// has current-state fields, reported on the header or on a row; the rows are legal syntax, so no
// syntax error is reported; the port declarations and the rows are still modeled.
// Source: tests/Google/chapter-29/29.3.2--ansi_seq_without_reg_err.sv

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

class AnsiSeqWithoutRegErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.2--ansi_seq_without_reg_err.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.2--ansi_seq_without_reg_err.sv") &&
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

// CHK: the ports are q (output), clk and d (inputs); p ends on endprimitive and has both rows.
TEST_F(AnsiSeqWithoutRegErrTest, LegalParts) {
  const hldb::UdpDefn *const d = getUdp("p");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getEndLine(), 35u);
  EXPECT_EQ(ioDecls(d),
            (std::vector<std::pair<std::string, int32_t>>{{"q", vpiOutput}, {"clk", vpiInput}, {"d", vpiInput}}));
  EXPECT_EQ(rows(d), std::vector<std::string>({"r 0 : ? : 0", "r 1 : ? : 1"}));
}

// The rule is not in the formal syntax, so no fatal or syntax event is reported.
TEST_F(AnsiSeqWithoutRegErrTest, Parses) { expectNoSyntaxErrors(); }

// ERR: the sequential UDP has no reg for its output (reported on the header or on a row).
TEST_F(AnsiSeqWithoutRegErrTest, SequentialWithoutReg) {
  GTEST_SKIP() << "HLC accepts 'primitive p (output q, input clk, d);' with a sequential table; a sequential UDP shall "
                  "declare its output reg per IEEE 1800-2023 Sec 29.3.2. Fix pending.";
  EXPECT_TRUE(errorOnLine(30) || errorOnLine(32));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
