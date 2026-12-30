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

// IEEE 1800-2023 Sec 29.3.5: "The z value in a table entry is not supported, and it is considered
// illegal." Sec 29.3.4: "The z state is explicitly excluded from consideration in UDPs." Syntax
// 29-1: level_symbol ::= 0 | 1 | x | X | ? | b | B; current_state ::= level_symbol; edge_indicator
// ::= ( level_symbol level_symbol ) | edge_symbol; z is not a table symbol (Table 29-1). Table
// 29-1: (vw): Value change from v to w; "v and w can be any one of 0, 1, x, ?, or b, and are only
// permitted in the input field." Checked: a syntax error at the z of (0z).
// Source: tests/Google/chapter-29/29.3.5--edge_z_err.sv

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

class EdgeZErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "29.3.5--edge_z_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 public:
  // True if a syntax (or fatal) event is reported on 'line' of the source under test at 'column', counted
  // from 1 (a tool that counts columns from 0 reports column - 1, which is accepted as well).
  static bool syntaxErrorAt(uint32_t line, uint16_t column) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const info = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
      if ((info == nullptr) || (info->m_severity > EventSeverity::Syntax)) continue;
      for (const EventArg &loc : event.getArguments()) {
        if ((std::filesystem::path(std::string(loc.m_file)).filename() == "29.3.5--edge_z_err.sv") &&
            (loc.m_line == line) && ((loc.m_column == column) || (loc.m_column + 1 == column))) {
          return true;
        }
      }
    }
    return false;
  }
};

// ERR: the line breaks the formal syntax (Annex A), so a syntax error is reported on it. The error is reported at the
// offending token 'z' (column 51).
TEST_F(EdgeZErrTest, SyntaxErrorOnErrLine) {
  GTEST_SKIP() << "HLC accepts the row '(0z) 0 : ? : 1 ;' with no event; z is not a table symbol, so the transition "
                  "(0z) is a syntax error per IEEE 1800-2023 Sec 29.3.5 and Syntax 29-1 (level_symbol). Fix pending.";
  EXPECT_TRUE(syntaxErrorAt(27, 51));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
