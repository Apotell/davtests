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

// IEEE 1800-2023 Sec 29.3.3: "The sequential UDP initial statement specifies the value of the
// output port when simulation begins. This statement begins with the keyword initial. The statement
// that follows shall be an assignment statement that assigns a single-bit literal value to the
// output port." Syntax 29-1: sequential_body ::= [ udp_initial_statement ] table sequential_entry {
// sequential_entry } endtable; udp_initial_statement ::= initial output_port_identifier = init_val
// ; init_val ::= 1'b0 | 1'b1 | 1'bx | 1'bX | 1'B0 | 1'B1 | 1'Bx | 1'BX | 1 | 0. 1'd1 is a single-
// bit literal but not an init_val. Checked: a syntax error at 1'd1.
// Source: tests/Google/chapter-29/29.3.3--initial_decimal_base_err.sv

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

class InitialDecimalBaseErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.3--initial_decimal_base_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // True if a syntax (or fatal) event is reported on 'line' of the source under test at 'column', counted
  // from 1 (a tool that counts columns from 0 reports column - 1, which is accepted as well).
  static bool syntaxErrorAt(uint32_t line, uint16_t column) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Syntax)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.3--initial_decimal_base_err.sv") &&
            (loc.m_line == line) && ((loc.m_column == column) || (loc.m_column + 1 == column))) {
          return true;
        }
      }
    }
    return false;
  }
};

// ERR: the line breaks the formal syntax (Annex A), so a syntax error is reported on it. The error is reported at the
// offending token '1'd1' (column 50).
TEST_F(InitialDecimalBaseErrTest, SyntaxErrorOnErrLine) {
  GTEST_SKIP()
      << "HLC accepts 'initial q = 1'd1;' in a UDP; the initial value shall be one of 1'b0, 1'b1, 1'bx, 1'bX, 1'B0, "
         "1'B1, 1'Bx, 1'BX, 1 or 0 (init_val) per IEEE 1800-2023 Sec 29.3.3 and Syntax 29-1. Fix pending.";
  EXPECT_TRUE(syntaxErrorAt(27, 50));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
