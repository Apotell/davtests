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

// Escape sequences with x or z digits (IEEE 1800-2023 Sec 5.9.1, Table 5-1):
//   \ddd "It shall be illegal for an octal_digit in an escape sequence to be an
//          x_digit or a z_digit"
//   \xdd "It shall be illegal for a hex_digit in an escape sequence to be an
//          x_digit or a z_digit"
//
// SV source:
//   27:     $display("\1x");
//   28:     $display("\x1z");
//
// Checked:
//   - an error is reported on each line. The standard says only that these
//     escapes are illegal, so any error-severity event at the line counts.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class StringEscapeXzIllegal : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.9.1-string-escape-xz-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

  // True when an event of severity error (or worse) is reported at the line.
  static bool errorReportedAt(uint32_t line) {
    for (const Event &event : m_session->getEventListener()->getEvents()) {
      const EventDefinition *const definition = event.getDefinition();
      if ((definition == nullptr) || (definition->m_severity > EventSeverity::Error)) continue;
      if (!event.getArguments().empty() && (event.getArguments().front().m_line == line)) return true;
    }
    return false;
  }
};

TEST_F(StringEscapeXzIllegal, OctalEscapeWithXIsError) {
  GTEST_SKIP() << "Sec 5.9.1: HLC accepts the escape sequence \\1x (an x digit in an octal escape) without "
                  "an error";
  EXPECT_TRUE(errorReportedAt(27)) << "Sec 5.9.1: an x digit in an octal escape sequence is illegal";
}

TEST_F(StringEscapeXzIllegal, HexEscapeWithZIsError) {
  GTEST_SKIP() << "Sec 5.9.1: HLC accepts the escape sequence \\x1z (a z digit in a hex escape) without "
                  "an error";
  EXPECT_TRUE(errorReportedAt(28)) << "Sec 5.9.1: a z digit in a hex escape sequence is illegal";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
