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

// IEEE 1800-2023 Sec 3.13 a): "The definitions name space unifies all the non-nested module,
// primitive, program, and interface identifiers defined outside all other declarations. Once a name
// is used to define a module, primitive, program, or interface within one compilation unit, the
// name shall not be used again (in any compilation unit) to declare another non-nested module,
// primitive, program, or interface outside all other declarations." Checked: an error for the
// second of two definitions of the UDP u_dup, reported on either definition; both definitions
// follow the formal syntax, so no syntax error is reported; the first definition is modeled (what a
// tool keeps of the second one is not defined).
// Source: tests/Google/chapter-29/29.3--udp_duplicate_name_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/table_entry.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class UdpDuplicateNameErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp_duplicate_name_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // Every UDP definition named 'name', in source order.
  static std::vector<const hldb::UdpDefn *> getUdps(std::string_view name) {
    std::vector<const hldb::UdpDefn *> result;
    if (m_design->getAllUdps() == nullptr) return result;
    for (const hldb::UdpDefn *const d : *m_design->getAllUdps()) {
      if (d->getName() == name) result.emplace_back(d);
    }
    return result;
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

  // True if an error (or worse) is reported on 'line' of the source under test.
  static bool errorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3--udp_duplicate_name_err.sv") &&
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

// CHK: the first definition of u_dup is modeled with its row.
TEST_F(UdpDuplicateNameErrTest, FirstDefinition) {
  const std::vector<const hldb::UdpDefn *> d = getUdps("u_dup");
  ASSERT_FALSE(d.empty());
  EXPECT_EQ(d[0]->getStartLine(), 30u);
  EXPECT_EQ(rows(d[0]), std::vector<std::string>({"0 : 0"}));
}

// Both definitions follow the formal syntax (the rule is semantic), so no fatal or syntax event is reported.
TEST_F(UdpDuplicateNameErrTest, Parses) { expectNoSyntaxErrors(); }

// ERR: the name u_dup is already defined (reported on either definition).
TEST_F(UdpDuplicateNameErrTest, SecondDefinition) { EXPECT_TRUE(errorOnLine(31) || errorOnLine(30)); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
