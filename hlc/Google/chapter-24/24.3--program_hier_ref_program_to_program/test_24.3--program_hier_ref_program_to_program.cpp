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

// A hierarchical reference from one program to another (IEEE 1800-2023 Sec 24.3, Sec 23.6):
//
//   module top;
//     program p1;
//       int value;
//       initial value = 7;
//     endprogram
//     program p2;
//       initial #1 $display("%0d", p1.value);
//     endprogram
//   endmodule
//
// The source is legal: it shall compile without errors. Programs may be nested in a module (Sec 24.3),
// and only a reference to a program signal from outside any program is an error; a reference from
// program p2 to the variable value of program p1 is legal. The name p1.value shall resolve to that
// variable.
//
// Source: tests/Google/chapter-24/24.3--program_hier_ref_program_to_program.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramHierRefProgramToProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_hier_ref_program_to_program.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Program *getNested(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::Program>(name, top->getPrograms());
  }
};

TEST_F(ProgramHierRefProgramToProgramTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramHierRefProgramToProgramTest, ProgramsAreNestedInTop) {
  ASSERT_NE(getTop(), nullptr) << "module 'top' not found";
  EXPECT_NE(getNested("p1"), nullptr) << "program 'p1' not found in module top";
  EXPECT_NE(getNested("p2"), nullptr) << "program 'p2' not found in module top";
}

TEST_F(ProgramHierRefProgramToProgramTest, ReportsCompProgramObsoleteUsageOnP1) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program p1;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p1"), 24, 11), nullptr) << "p1 at line 24";
}

TEST_F(ProgramHierRefProgramToProgramTest, P1AssignsSeven) {
  const hldb::Program *const p1 = getNested("p1");
  ASSERT_NE(p1, nullptr) << "program 'p1' not found in module top";
  ASSERT_NE(p1->getProcesses(), nullptr);
  ASSERT_EQ(p1->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(p1->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr) << "initial procedure not found in p1";
  const hldb::Assignment *const assign = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("value", p1->getVariables()));
  const hldb::Constant *const seven = assign->getRhs<hldb::Constant>();
  ASSERT_NE(seven, nullptr);
  EXPECT_EQ(seven->getDecompile(), std::string_view("7"));
}

TEST_F(ProgramHierRefProgramToProgramTest, P2ReadsP1Value) {
  const hldb::Program *const p1 = getNested("p1");
  const hldb::Program *const p2 = getNested("p2");
  ASSERT_NE(p1, nullptr) << "program 'p1' not found in module top";
  ASSERT_NE(p2, nullptr) << "program 'p2' not found in module top";
  ASSERT_NE(p2->getProcesses(), nullptr);
  ASSERT_EQ(p2->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(p2->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr) << "initial procedure not found in p2";

  // #1 $display("%0d", p1.value);
  const hldb::DelayControl *const delay = initial->getStmt<hldb::DelayControl>();
  ASSERT_NE(delay, nullptr) << "the initial procedure shall start with a delay control";
  const hldb::Constant *const one = delay->getDelay<hldb::Constant>();
  ASSERT_NE(one, nullptr);
  EXPECT_EQ(one->getDecompile(), std::string_view("1"));
  const hldb::SysTaskCall *const call = delay->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("$display"));
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 2u);
  const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(call->getArguments()->at(1));
  ASSERT_NE(arg, nullptr);
  const hldb::RefObj *const path = arg->getHighConn<hldb::RefObj>();
  ASSERT_NE(path, nullptr);
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  EXPECT_EQ(hldb::getActual<hldb::Program>(path->getPathElems()->at(0)), p1);
  const hldb::Variable *const value = hldb::findByName<hldb::Variable>("value", p1->getVariables());
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(path->getPathElems()->at(1)), value);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(path), value);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
