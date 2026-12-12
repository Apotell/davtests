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

// Test for tests/Google/chapter-23/chapter-23_testsuit-1/23.2.2--port-event.sv
//
// THE SOURCE
//
//   20: module m(input event e);
//   21: endmodule
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// "A port can be a declaration of an interface, an event, or a variable or
// net of any allowed data type" (23.2.2). In the ANSI header, "input event e"
// is a variable_port_header (port_direction followed by variable_port_type,
// Syntax 23-4) whose data_type is the alternative "event" of data_type
// (A.2.2.1). So m has one input port e of type event, port index 0 (37.14
// detail 9), whose typespec is an event typespec.
//
// WHAT IS CHECKED (one fact per test, in source order)
//
//   CompilesWithoutErrors      no fatal, syntax or error diagnostic
//   PortEIsAnEventInput        one port e, index 0, vpiInput, event typespec
//   PortLowConnIsNamedEventE   the port connects to the named event e of m
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - Triggering or waiting on e. Events are Clause 15; this file is only
//     about declaring an event as a port.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_event.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typespec.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
constexpr std::string_view kSourceFileName = "23.2.2--port-event.sv";

bool endsWith(std::string_view text, std::string_view suffix) {
  return (text.size() >= suffix.size()) && (text.substr(text.size() - suffix.size()) == suffix);
}

// True for an error-class event: fatal, syntax or error severity.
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

class PortEventTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "port_event.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static std::string allEvents() {
    hlc::EventListener *const listener = m_session->getEventListener();
    std::ostringstream oss;
    for (const Event &event : listener->getEvents()) {
      if (isErrorClass(event)) oss << describeEvent(event);
    }
    return oss.str();
  }

  static const hldb::Module *findModule() {
    if ((m_design == nullptr) || (m_design->getAllModules() == nullptr)) return nullptr;
    for (const hldb::Module *module : *m_design->getAllModules()) {
      if (endsWith(module->getFile(), kSourceFileName) && (module->getDefName() == std::string_view("m")))
        return module;
    }
    return nullptr;
  }
};

TEST_F(PortEventTest, CompilesWithoutErrors) { EXPECT_EQ(allEvents(), ""); }

TEST_F(PortEventTest, PortEIsAnEventInput) {
  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 1u);
  const hldb::Port *const port = module->getPorts()->front();
  EXPECT_EQ(port->getName(), "e");
  EXPECT_EQ(port->getPortIndex(), 0);
  EXPECT_EQ(port->getDirection(), vpiInput);
  const hldb::Typespec *const typespec = hldb::getTypespec(port);
  ASSERT_NE(typespec, nullptr);
  EXPECT_EQ(typespec->getAnyType(), hldb::AnyType::EventTypespec);
}

// 23.2.2: the port is a declaration of an event, so inside m the port's low
// connection is the named event e (6.17), not a net: an event is not a data
// type a net can have (6.7.1).
TEST_F(PortEventTest, PortLowConnIsNamedEventE) {
  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);
  const hldb::Port *const port = hldb::findByName<hldb::Port>("e", module->getPorts());
  ASSERT_NE(port, nullptr);
  const hldb::Any *const actual = hldb::getActual(port->getLowConn());
  ASSERT_NE(actual, nullptr) << "the low connection of port e is not bound";
  EXPECT_EQ(actual->getAnyType(), hldb::AnyType::NamedEvent);
  EXPECT_EQ(actual->getName(), std::string_view("e"));
  const hldb::NamedEvent *const event = hldb::findByName<hldb::NamedEvent>("e", module->getNamedEvents());
  EXPECT_EQ(event, actual) << "the named event e is declared in m";
  EXPECT_EQ(hldb::findByName<hldb::Net>("e", module->getNets()), nullptr) << "e is an event, not a net";
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
