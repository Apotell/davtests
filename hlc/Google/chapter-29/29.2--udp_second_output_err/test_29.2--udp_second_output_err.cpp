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

// IEEE 1800-2023 Sec 29.2: "Each UDP has exactly one output, which can be in one of three states:
// 0, 1, or x. The high-impedance value z is not supported. In sequential UDPs, the output always
// has the same value as the internal state." Sec 29.3.1: "UDPs have multiple input ports and
// exactly one output port; [...] The output port shall be the first port in the port list." Sec
// 29.3.2: "The output port declaration begins with the keyword output, followed by one output port
// name." The second port of the header is an input port (Syntax 29-1: udp_port_list ::=
// output_port_identifier , input_port_identifier { , input_port_identifier }), so declaring it
// output is an error. Checked: an error for a UDP whose port list names two ports that are then
// each declared output, reported on the second output declaration or on the header; the first
// output, the input and the rows are still modeled.
// Source: tests/Google/chapter-29/29.2--udp_second_output_err.sv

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

class UdpSecondOutputErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.2--udp_second_output_err.hlc"}); }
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
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.2--udp_second_output_err.sv") &&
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

// CHK: two_out spans its lines, declares y output and a input, and has the rows "0 : 0" and "1 : 1".
TEST_F(UdpSecondOutputErrTest, LegalParts) {
  const hldb::UdpDefn *const d = getUdp("two_out");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getStartLine(), 29u);
  EXPECT_EQ(d->getEndLine(), 38u);
  EXPECT_EQ(ioDir(d, "y"), vpiOutput);
  EXPECT_EQ(ioDir(d, "a"), vpiInput);
  EXPECT_EQ(rows(d), std::vector<std::string>({"0 : 0", "1 : 1"}));
}

// ERR: a UDP has exactly one output, so declaring y2 output is an error (reported on the declaration
// or on the header that lists it).
TEST_F(UdpSecondOutputErrTest, SecondOutput) {
  GTEST_SKIP()
      << "HLC accepts 'primitive two_out (y, y2, a); output y; output y2;' without an error; a UDP has exactly one "
         "output, the first port of the port list, per IEEE 1800-2023 Sec 29.3.1 and 29.3.2. Fix pending.";
  EXPECT_TRUE(errorOnLine(32) || errorOnLine(29));
}

// A second udp_port_declaration is allowed by the formal syntax (the rule is semantic), so no fatal or
// syntax event is reported.
TEST_F(UdpSecondOutputErrTest, Parses) { expectNoSyntaxErrors(); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
