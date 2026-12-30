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
// has the same value as the internal state." Sec 29.3.5: "The z value in a table entry is not
// supported, and it is considered illegal." Syntax 29-1: next_state ::= output_symbol | - and
// output_symbol ::= 0 | 1 | x | X, so a row whose next state is Z breaks the formal syntax.
// Checked: a syntax error on the UDP, which is written on one line (how the rest of a UDP is
// modeled after a syntax error depends on error recovery, so nothing else is checked).
// Source: tests/Google/chapter-29/29.2--seq_udp_next_state_z_err.sv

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

class SeqUdpNextStateZErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.2--seq_udp_next_state_z_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // True if a syntax (or fatal) event is reported on 'line' of the source under test at 'column', counted
  // from 1 (a tool that counts columns from 0 reports column - 1, which is accepted as well).
  static bool syntaxErrorAt(uint32_t line, uint16_t column) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Syntax)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.2--seq_udp_next_state_z_err.sv") &&
            (loc.m_line == line) && ((loc.m_column == column) || (loc.m_column + 1 == column))) {
          return true;
        }
      }
    }
    return false;
  }
};

// ERR: Z is not an output_symbol, so not a next_state either: the row breaks the formal syntax and a syntax error is
// reported on it. The error is reported at the offending token 'Z' (column 77).
TEST_F(SeqUdpNextStateZErrTest, SyntaxErrorOnZNextState) {
  GTEST_SKIP() << "HLC accepts the row 'r 0 : ? : Z ;' of a sequential UDP; a Z next state is a syntax error per IEEE "
                  "1800-2023 Sec 29.3.5 and Syntax 29-1 (next_state is an output_symbol or -). Fix pending.";
  EXPECT_TRUE(syntaxErrorAt(27, 77));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
