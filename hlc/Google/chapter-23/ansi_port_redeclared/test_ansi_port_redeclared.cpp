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

// Test for tests/Google/chapter-23/chapter-23_testsuit-1/23.2.2.2--ansi-port-redeclared.sv
//
// THE SOURCE
//
//   19: module m(input [7:0] a);
//   20:   wire [7:0] a;
//   21: endmodule
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// "Each port declaration provides the complete information about the port.
// ... The port identifier shall not be redeclared, in part or in full,
// inside the module body." (23.2.2.2). The LRM's ANSI version of Example 1
// repeats it: "It is illegal to redeclare any ports of the module in the
// body of the module." a is an ANSI port, so "wire [7:0] a;" on line 20 is
// an error, even though its range matches.
//
// WHAT IS CHECKED (one fact per test, in source order)
//
//   AnsiHeaderIsAccepted          no fatal, syntax or error diagnostic on
//                                 line 19
//   BodyRedeclarationIsAnError    at least one such diagnostic on line 20
//   NoErrorAfterTheRedeclaration  none on line 21 or later
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - The diagnostic's code or wording. The LRM requires an error, not a
//     particular message.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace hlc {
namespace {
constexpr uint32_t kHeaderLine = 19;
constexpr uint32_t kRedeclarationLine = 20;

// The line an event points at, or 0 when it carries no location.
uint32_t lineOf(const Event &event) { return event.getArguments().empty() ? 0 : event.getArguments().front().m_line; }

// True for an error-class event: one whose severity is fatal, syntax or error.
bool isErrorClass(const Event &event) {
  const EventDefinition *const eventDefinition = hldb::findEventDefinition(hlc::getEventTable(), event.getType());
  if (eventDefinition == nullptr) return false;
  const EventSeverity severity = eventDefinition->m_severity;
  return (severity == EventSeverity::Fatal) || (severity == EventSeverity::Syntax) ||
         (severity == EventSeverity::Error);
}

// One event as hldb::renderEvent() prints it, one line per output line, so that a
// failing test shows what was reported and where.
std::string describeEvent(const Event &event) {
  std::ostringstream oss;
  const std::vector<std::string> lines = hldb::renderEvent(event);
  std::copy(lines.cbegin(), lines.cend(), std::ostream_iterator<std::string>(oss, "\n"));
  return oss.str();
}
}  // namespace

class AnsiPortRedeclaredTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ansi_port_redeclared.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Every error-class event on lines firstLine..lastLine, described as by describeEvent();
  // empty when there is none.
  static std::string eventsOnLines(uint32_t firstLine, uint32_t lastLine) {
    hlc::EventListener *const listener = m_session->getEventListener();
    std::ostringstream oss;
    for (const Event &event : listener->getEvents()) {
      const uint32_t line = lineOf(event);
      if (isErrorClass(event) && (line >= firstLine) && (line <= lastLine)) oss << describeEvent(event);
    }
    return oss.str();
  }
};

TEST_F(AnsiPortRedeclaredTest, AnsiHeaderIsAccepted) { EXPECT_EQ(eventsOnLines(kHeaderLine, kHeaderLine), ""); }

TEST_F(AnsiPortRedeclaredTest, BodyRedeclarationIsAnError) {
  ASSERT_NE(m_session, nullptr);
  ASSERT_NE(m_session->getEventListener(), nullptr);
  // IEEE 1800-2023 23.2.2.2 (p.734): "The port identifier shall not be redeclared, in part or in
  // full, inside the module body." Reported at the body declaration of a (20:14).
  ASSERT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "a", kRedeclarationLine, 14), nullptr)
      << "wire a redeclares ANSI port a and must be reported";
}

TEST_F(AnsiPortRedeclaredTest, NoErrorAfterTheRedeclaration) {
  EXPECT_EQ(eventsOnLines(kRedeclarationLine + 1, std::numeric_limits<uint32_t>::max()), "");
}
TEST_F(AnsiPortRedeclaredTest, BodyRedeclarationIsADuplicate) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "a", 20, 14), nullptr)
      << "IEEE 1800-2023 23.2.2.2: an ANSI port shall not be redeclared in the module body";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
