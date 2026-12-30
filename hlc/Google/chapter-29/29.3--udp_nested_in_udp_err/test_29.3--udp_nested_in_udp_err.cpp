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

// IEEE 1800-2023 Sec 29.3: "UDP definitions are independent of modules; they are at the same level
// as module definitions in the syntax hierarchy. They can appear anywhere in the source text,
// either before or after they are instantiated inside a module. They shall not appear between the
// keywords module...endmodule, program...endprogram, interface...endinterface, or
// package...endpackage." Syntax 29-1: udp_body is a combinational_body or a sequential_body, which
// hold only an optional udp_initial_statement and a table; neither can hold another
// udp_declaration. Checked: a syntax error at the inner primitive keyword; both UDPs are written on
// one line (how the rest of a UDP is modeled after a syntax error depends on error recovery, so
// nothing else is checked).
// Source: tests/Google/chapter-29/29.3--udp_nested_in_udp_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/any.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace hlc {

class UdpNestedInUdpErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3--udp_nested_in_udp_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // True if a syntax (or fatal) event is reported on 'line' of the source under test at 'column', counted
  // from 1 (a tool that counts columns from 0 reports column - 1, which is accepted as well).
  static bool syntaxErrorAt(uint32_t line, uint16_t column) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Syntax)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3--udp_nested_in_udp_err.sv") &&
            (loc.m_line == line) && ((loc.m_column == column) || (loc.m_column + 1 == column))) {
          return true;
        }
      }
    }
    return false;
  }
};

// ERR: the line breaks the formal syntax (Annex A), so a syntax error is reported on it. The error is reported at the
// offending token 'primitive' (column 67).
TEST_F(UdpNestedInUdpErrTest, SyntaxErrorOnErrLine) { EXPECT_TRUE(syntaxErrorAt(27, 67)); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
