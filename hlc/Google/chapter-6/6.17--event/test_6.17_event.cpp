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

// Tests for 6.17--event.sv (tags: 6.17)
//   module top();
//     event a;
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.17 "Event data type"):
//   "An identifier declared as an event data type is called a named
//   event." "event" is a data_type, never a net_type (6.7), so "event a;"
//   declares no net. The object model holds a named event as its own
//   object (NamedEvent, IEEE 1800-2023 37.27), not in the module's nets or
//   variables. This file has no :should_fail_because: tag -- it is legal.
//
// What is checked:
//   - module top exists and has no nets or variables
//   - "a" is a NamedEvent of top whose type resolves to an EventTypespec
//   - "a" has no initializer (the source gives none)
//   - top has no processes, no continuous assignments
//   - compiler reports zero errors
//
// What is NOT checked and why:
//   - event assignment, comparison and null (6.17): this fixture has none.
//   - triggering and waiting: simulation, out of scope.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/event_typespec.h>
#include <hldb/module.h>
#include <hldb/named_event.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>

namespace hlc {

class EventTypeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.17--event.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

TEST_F(EventTypeTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(EventTypeTest, ModuleHasNoNetsAndNoVariables) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getNets() == nullptr || top->getNets()->empty())
      << "'event a' declares a named event, not a net (IEEE 1800-2023 6.17)";
  EXPECT_TRUE(top->getVariables() == nullptr || top->getVariables()->empty())
      << "a named event is held as a NamedEvent, not among the variables (IEEE 1800-2023 37.27)";
}

TEST_F(EventTypeTest, AIsNamedEvent) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::NamedEvent *const ne = hldb::findByName<hldb::NamedEvent>("a", top->getNamedEvents());
  ASSERT_NE(ne, nullptr)
      << "'event a' should be a NamedEvent (IEEE 1800-2023 6.17)";
}

TEST_F(EventTypeTest, ATypespecIsEventTypespec) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::NamedEvent *const ne = hldb::findByName<hldb::NamedEvent>("a", top->getNamedEvents());
  ASSERT_NE(ne, nullptr);
  const hldb::RefTypespec *const rts = ne->getTypespec();
  ASSERT_NE(rts, nullptr) << "named event 'a' has no typespec";
  ASSERT_NE(rts->getActual(), nullptr);
  EXPECT_EQ(rts->getActual()->getAnyType(), hldb::AnyType::EventTypespec)
      << "'a' is declared with the event data type (IEEE 1800-2023 6.17)";
}

TEST_F(EventTypeTest, AHasNoInitializer) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::NamedEvent *const ne = hldb::findByName<hldb::NamedEvent>("a", top->getNamedEvents());
  ASSERT_NE(ne, nullptr);
  EXPECT_EQ(ne->getExpr(), nullptr) << "'event a;' has no initializer";
}

TEST_F(EventTypeTest, NoProcesses) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getProcesses() == nullptr || top->getProcesses()->empty());
}

TEST_F(EventTypeTest, NoContAssigns) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getContAssigns() == nullptr || top->getContAssigns()->empty());
}

TEST_F(EventTypeTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
