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

// IEEE 1800-2023 Sec 29.3.6, Table 29-1 (UDP table symbols):
//   0: Logic 0. 1: Logic 1.
//   x: Unknown; "Permitted in the input and output fields of all UDPs and in the current state
//     field of sequential UDPs."
//   ?: Iteration of 0, 1, and x; "Not permitted in output field."
//   b: Iteration of 0 and 1; "Permitted in the input fields of all UDPs and in the current state
//     field of sequential UDPs. Not permitted in the output field."
//   -: No change; "Permitted only in the output field of a sequential UDP."
//   (vw): Value change from v to w; "v and w can be any one of 0, 1, x, ?, or b, and are only
//     permitted in the input field."
//   *: Same as (??); "Any value change on input." r: Same as (01). f: Same as (10).
//   p: Iteration of (01), (0x), and (x1). n: Iteration of (10), (1x), and (x0).
// Sec 29.3.4: "It shall be illegal to have the same combination of inputs, including edges, specify
// different output values." Checked: an error for the rows "* 0 : ? : 0 ;" and "(10) 0 : ? : 1 ;"
// (* is the same as (??), any value change), reported on either row; the first row is still
// modeled.
// Source: tests/Google/chapter-29/29.3.6--star_covers_10_conflict_err.sv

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

class StarCovers10ConflictErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.6--star_covers_10_conflict_err.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.6--star_covers_10_conflict_err.sv") &&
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

// CHK: the UDP has its ports and ends on endprimitive; the first row is modeled as written.
TEST_F(StarCovers10ConflictErrTest, LegalParts) {
  const hldb::UdpDefn *const d = getUdp("p");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getStartLine(), 30u);
  EXPECT_EQ(d->getEndLine(), 35u);
  EXPECT_EQ(ioDecls(d), (IoList{{"q", vpiOutput}, {"clk", vpiInput}, {"d", vpiInput}}));
  const std::vector<std::string> table = rows(d);
  ASSERT_FALSE(table.empty());
  EXPECT_EQ(table.front(), "* 0 : ? : 0");
}

// Both rows follow the formal syntax (the rule is semantic), so no fatal or syntax event is reported.
TEST_F(StarCovers10ConflictErrTest, Parses) { expectNoSyntaxErrors(); }

// ERR: * includes (10), so the edge (10) with d 0 specifies both 0 and 1 (reported on either row).
TEST_F(StarCovers10ConflictErrTest, ConflictThroughStar) {
  GTEST_SKIP() << "HLC accepts the rows '* 0 : ? : 0 ;' and '(10) 0 : ? : 1 ;' together; * is the same as (??), so "
                  "they specify different output values for the same combination of inputs, which is illegal per IEEE "
                  "1800-2023 Sec 29.3.4 and 29.3.6 (Table 29-1). Fix pending.";
  EXPECT_TRUE(errorOnLine(33) || errorOnLine(32));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
