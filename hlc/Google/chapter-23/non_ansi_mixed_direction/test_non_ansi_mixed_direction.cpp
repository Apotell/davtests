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

// Test for tests/Google/chapter-23/chapter-23_testsuit-1/23.2.2.1--non-ansi-mixed-direction.sv
//
// THE SOURCE
//
//   19: module mixed_direction(.p({a, e}));
//   20:   input a;
//   21:   output e;
//   22: endmodule
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// Example 7 of 23.2.2.1: "Explicitly named port with mix of input and output
// directions". The LRM annotates it: "p contains both input and output
// directions." The object model's vpiDirection has a value for exactly this
// case, vpiMixedIO ("mixed input-output", vpi_user.h, Annex K). p is an
// explicit port (vpiExplicitName, 37.14), its port expression {a, e} is its
// low connection (37.14 detail 4), and as mixed_direction is never
// instantiated it has no high connection (37.14 detail 10). Each identifier
// of the expression keeps the direction of its own port declaration: every
// port declaration is reached through the module's vpiIODecl (37.13), so a
// has an input io decl and e an output one, each with its net as vpiExpr
// (37.13 detail 2).
//
// WHAT IS CHECKED (one fact per test, in source order)
//
//   CompilesWithoutErrors      no fatal, syntax or error diagnostic
//   OneExplicitPortP           one port, p, vpiExplicitName TRUE
//   PortPIsMixedIO             vpiDirection vpiMixedIO
//   PortPExpressionIsLowConn   p has a vpiLowConn and no vpiHighConn
//   PartsKeepTheirDirections   io decl a is an input, e an output, each naming its net
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - The shape of the concatenation {a, e}. That is the expression model,
//     outside 23.2.2.1.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {
namespace {
constexpr std::string_view kSourceFileName = "23.2.2.1--non-ansi-mixed-direction.sv";

bool endsWith(std::string_view text, std::string_view suffix) {
  return (text.size() >= suffix.size()) && (text.substr(text.size() - suffix.size()) == suffix);
}

template <typename T>
const T *findFromSourceFile(const hldb::CollectionT<T> *collection) {
  if (collection != nullptr) {
    for (const T *object : *collection) {
      if (endsWith(object->getFile(), kSourceFileName)) return object;
    }
  }
  return nullptr;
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

class NonAnsiMixedDirectionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "non_ansi_mixed_direction.hlc"}); }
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
    return (m_design == nullptr) ? nullptr : findFromSourceFile(m_design->getAllModules());
  }

  static const hldb::Port *findPortP() {
    const hldb::Module *const module = findModule();
    if ((module == nullptr) || (module->getPorts() == nullptr) || (module->getPorts()->size() != 1)) return nullptr;
    return module->getPorts()->front();
  }
};

TEST_F(NonAnsiMixedDirectionTest, CompilesWithoutErrors) { EXPECT_EQ(allEvents(), ""); }

TEST_F(NonAnsiMixedDirectionTest, OneExplicitPortP) {
  const hldb::Port *const port = findPortP();
  ASSERT_NE(port, nullptr);
  EXPECT_EQ(port->getName(), std::string_view("p"));
  EXPECT_TRUE(port->getExplicitName());
}

TEST_F(NonAnsiMixedDirectionTest, PortPIsMixedIO) {
  const hldb::Port *const port = findPortP();
  ASSERT_NE(port, nullptr);
  EXPECT_EQ(port->getDirection(), vpiMixedIO);
}

TEST_F(NonAnsiMixedDirectionTest, PortPExpressionIsLowConn) {
  const hldb::Port *const port = findPortP();
  ASSERT_NE(port, nullptr);
  EXPECT_NE(port->getLowConn(), nullptr);
  EXPECT_EQ(port->getHighConn(), nullptr);
}

TEST_F(NonAnsiMixedDirectionTest, PartsKeepTheirDirections) {
  // a keeps the direction of "input a;" and e that of "output e;" (23.2.2.1 Example 7), each through
  // its own io decl (37.13). Its vpiExpr is the net it declares: a ref obj is returned only for a
  // ref, interface or modport port (37.13 detail 2).
  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);
  const std::pair<std::string_view, int32_t> expected[] = {{"a", vpiInput}, {"e", vpiOutput}};
  for (const auto &[name, direction] : expected) {
    const hldb::IODecl *const iodecl = hldb::findByName<hldb::IODecl>(name, module->getIODecls());
    ASSERT_NE(iodecl, nullptr) << name;
    EXPECT_EQ(iodecl->getDirection(), direction) << name;
    ASSERT_NE(iodecl->getExpr(), nullptr) << name;
    EXPECT_EQ(iodecl->getExpr(), hldb::findByName<hldb::Net>(name, module->getNets())) << name;
  }
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
