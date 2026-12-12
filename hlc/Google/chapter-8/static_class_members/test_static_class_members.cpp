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

// IEEE 1800-2023 Sec 8.9: a static class property is shared by every object of the class; any
// other class property belongs to an object. Sec 37.3.7: vpiAutomatic is false for a static object
// and true for a non-static one, and vpiAllocScheme tells how its memory is allocated:
// vpiDynamicScheme for "a class object or part thereof", vpiOtherScheme for a static object.
// The static class item qualifier may appear with rand, local and protected, in any order.
// Sec 6.21: a non-static class property may be written with a nonblocking assignment
// (p.id <= 1, line 40); only continuous and procedural continuous assignments are forbidden for it.
// A static method may create an object: "inst = new();" in the static get() (line 32) is legal
// (Sec 8.7, 8.10), so the file compiles without errors.
// Arguments: static_class_members.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/named_event.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class StaticClassMembersTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "static_class_members.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::ClassDefn *getPacket() {
    const hldb::Module *const top = getTop();
    return (top != nullptr) ? hldb::findByDefName<hldb::ClassDefn>("Packet", top->getClassDefns()) : nullptr;
  }

  static const hldb::Variable *getProperty(std::string_view name) {
    const hldb::ClassDefn *const packet = getPacket();
    return (packet != nullptr) ? hldb::findByName<hldb::Variable>(name, packet->getVariables()) : nullptr;
  }

  static const hldb::NamedEvent *getEvent(std::string_view name) {
    const hldb::ClassDefn *const packet = getPacket();
    return (packet != nullptr) ? hldb::findByName<hldb::NamedEvent>(name, packet->getNamedEvents()) : nullptr;
  }

  static void expectStatic(std::string_view name) {
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr) << "property '" << name << "' not found";
    EXPECT_FALSE(property->getAutomatic()) << "37.3.7: a static class property is static";
    EXPECT_EQ(property->getAllocScheme(), vpiOtherScheme) << "37.3.7: a static object is vpiOtherScheme";
  }
};

TEST_F(StaticClassMembersTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(StaticClassMembersTest, StaticPropertyIsStatic) { expectStatic("fileID"); }

TEST_F(StaticClassMembersTest, NonStaticPropertyBelongsToTheObject) {
  const hldb::Variable *const id = getProperty("id");
  ASSERT_NE(id, nullptr);
  EXPECT_TRUE(id->getAutomatic()) << "37.3.7: a non-static class property is non-static";
  EXPECT_EQ(id->getAllocScheme(), vpiDynamicScheme) << "37.3.7: a member of a class object is vpiDynamicScheme";
  EXPECT_EQ(id->getVisibility(), vpiPublicVis);
}

TEST_F(StaticClassMembersTest, StaticWithRand) {
  expectStatic("rs");
  const hldb::Variable *const rs = getProperty("rs");
  ASSERT_NE(rs, nullptr);
  EXPECT_EQ(rs->getRandType(), vpiRand);
}

TEST_F(StaticClassMembersTest, StaticWithLocal) {
  expectStatic("sl");
  const hldb::Variable *const sl = getProperty("sl");
  ASSERT_NE(sl, nullptr);
  EXPECT_EQ(sl->getVisibility(), vpiLocalVis);
}

TEST_F(StaticClassMembersTest, ProtectedBeforeStatic) {
  expectStatic("ps");
  const hldb::Variable *const ps = getProperty("ps");
  ASSERT_NE(ps, nullptr);
  EXPECT_EQ(ps->getVisibility(), vpiProtectedVis);
}

TEST_F(StaticClassMembersTest, StaticNamedEventIsStatic) {
  const hldb::NamedEvent *const se = getEvent("se");
  ASSERT_NE(se, nullptr);
  EXPECT_FALSE(se->getAutomatic());
  EXPECT_EQ(se->getAllocScheme(), vpiOtherScheme);
}

TEST_F(StaticClassMembersTest, NonStaticNamedEventBelongsToTheObject) {
  const hldb::NamedEvent *const e = getEvent("e");
  ASSERT_NE(e, nullptr);
  EXPECT_TRUE(e->getAutomatic());
  EXPECT_EQ(e->getAllocScheme(), vpiDynamicScheme);
}

// always @(posedge clk) p.id <= 1;
TEST_F(StaticClassMembersTest, NonblockingAssignmentToNonStaticProperty) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  const hldb::Always *always = nullptr;
  for (const hldb::Process *const process : *top->getProcesses()) {
    if ((always = any_cast<hldb::Always>(process)) != nullptr) break;
  }
  ASSERT_NE(always, nullptr);
  const hldb::EventControl *const control = always->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr);
  const hldb::Assignment *const assignment = control->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr);
  EXPECT_FALSE(assignment->getBlocking());
  const hldb::RefObj *const lhs = assignment->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), getProperty("id"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
