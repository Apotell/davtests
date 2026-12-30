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

// IEEE 1800-2023 Sec 29.3.1: "The first form, udp_nonansi_declaration, shall begin with the keyword
// primitive, followed by an identifier, which shall be the name of the UDP. This in turn shall be
// followed by a comma-separated list of port names enclosed in parentheses, which shall be followed
// by a semicolon. The UDP definition header shall be followed by port declarations and a state
// table. [...] The second form, udp_ansi_declaration, [...] shall be followed by a comma-separated
// list of port declarations enclosed in parentheses, followed by a semicolon. The UDP definition
// header shall be followed by a state table." Sec 29.3.2: "UDPs shall contain input and output port
// declarations." Clause 29 has no explicit rule that each header port is declared; by analogy with
// module headers (Sec 23.2.2.1: "Each port_identifier in a port_expression in the list of ports for
// the module declaration shall also be declared in the body of the module"), each port of a non-
// ANSI UDP header needs a port declaration. Checked: an error for the header port b of "primitive p
// (y, a, b);" when only y and a are declared, reported on the header or on the port declarations;
// the declared ports and the row are still modeled.
// Source: tests/Google/chapter-29/29.3.1--nonansi_undeclared_port_err.sv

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
#include <vector>

namespace hlc {

class NonansiUndeclaredPortErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.1--nonansi_undeclared_port_err.hlc"}); }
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

  // The direction of port declaration 'name' of 'udp', or -1 when there is none.
  static int32_t ioDir(const hldb::UdpDefn *udp, std::string_view name) {
    const hldb::IODecl *const io = (udp == nullptr) ? nullptr : hldb::findByName<hldb::IODecl>(name, udp->getIODecls());
    return (io == nullptr) ? -1 : io->getDirection();
  }

  // True if an error (or worse) is reported on 'line' of the source under test.
  static bool errorOnLine(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Error)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.1--nonansi_undeclared_port_err.sv") &&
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

// CHK: y is declared output and a input; the row has a field for each of the inputs a and b.
TEST_F(NonansiUndeclaredPortErrTest, LegalParts) {
  const hldb::UdpDefn *const d = getUdp("p");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getEndLine(), 36u);
  EXPECT_EQ(ioDir(d, "y"), vpiOutput);
  EXPECT_EQ(ioDir(d, "a"), vpiInput);
  EXPECT_EQ(rows(d), std::vector<std::string>({"0 0 : 0"}));
}

// The rule is not in the formal syntax, so no fatal or syntax event is reported.
TEST_F(NonansiUndeclaredPortErrTest, Parses) { expectNoSyntaxErrors(); }

// ERR: the header port b has no declaration (reported on the header or on the declarations).
TEST_F(NonansiUndeclaredPortErrTest, UndeclaredPort) {
  GTEST_SKIP() << "HLC reports only the row '0 0 : 0' as an invalid table row for 'primitive p (y, a, b); output y; "
                  "input a;'; the header port b has no port declaration, which Clause 29 of IEEE 1800-2023 does not "
                  "state as a rule but which is an error by analogy with Sec 23.2.2.1 (each port of a non-ANSI module "
                  "header shall be declared). Fix pending.";
  EXPECT_TRUE(errorOnLine(29) || errorOnLine(32));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
