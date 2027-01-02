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

// IEEE 1800-2023 Sec 17.7: "All variables defined in a checker body shall have static lifetimes."
// Checker c_assign is legal: assignments to checker variables (Sec 17.7.1). The checkers after it declare
// design elements, which Sec 17.2 forbids.
// Arguments: checker_automatic_variable.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assignment.h>
#include <hldb/checker_decl.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/func_call.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class CheckerAutomaticVariableTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "checker_automatic_variable.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::CheckerDecl *findChecker(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::CheckerDecl *const c = hldb::findByDefName<hldb::CheckerDecl>(name, unit->getCheckerDecls())) {
        return c;
      }
    }
    return nullptr;
  }

  // The assignment to 'variable' in an 'always_ff @(...)' of the checker.
  static const hldb::Assignment *findAssignment(const hldb::CheckerDecl *checker, const hldb::Variable *variable) {
    if (checker->getProcesses() == nullptr) return nullptr;
    for (const hldb::Process *const process : *checker->getProcesses()) {
      const hldb::Always *const always = any_cast<hldb::Always>(process);
      if ((always == nullptr) || (always->getAlwaysType() != vpiAlwaysFF)) continue;
      const hldb::EventControl *const control = always->getStmt<hldb::EventControl>();
      const hldb::Assignment *const assignment = (control == nullptr) ? nullptr : control->getStmt<hldb::Assignment>();
      if ((assignment != nullptr) && (hldb::getActual<hldb::Any>(assignment->getLhs()) == variable)) return assignment;
    }
    return nullptr;
  }
};

TEST_F(CheckerAutomaticVariableTest, ReportsAutomaticCheckerVariable) {
  EXPECT_NE(findEvent(EventType::IllegalAutomaticLifetime, "v", 20, 19), nullptr) << "automatic v in checker c";
}

// IEEE 1800-2023 Sec 17.7.1: "The left-hand side of a nonblocking assignment may contain a free checker
// variable."
TEST_F(CheckerAutomaticVariableTest, NonblockingAssignmentToFreeVariable) {
  const hldb::CheckerDecl *const checker = findChecker("c_assign");
  ASSERT_NE(checker, nullptr);
  const hldb::Variable *const fr = hldb::findByName<hldb::Variable>("fr", checker->getVariables());
  ASSERT_NE(fr, nullptr);
  EXPECT_EQ(fr->getRandType(), vpiRand);
  const hldb::Assignment *const assignment = findAssignment(checker, fr);
  ASSERT_NE(assignment, nullptr);
  EXPECT_FALSE(assignment->getBlocking());
  const hldb::Operation *const rhs = assignment->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getOpType(), vpiNotOp);
}

// IEEE 1800-2023 Sec 17.7.1: "The right-hand side of a checker variable assignment may contain the
// sequence method triggered (see 16.13.6)."
TEST_F(CheckerAutomaticVariableTest, SequenceTriggeredInAssignment) {
  const hldb::CheckerDecl *const checker = findChecker("c_assign");
  ASSERT_NE(checker, nullptr);
  const hldb::SequenceDecl *const sequence = hldb::findByName<hldb::SequenceDecl>("s", checker->getSequenceDecls());
  ASSERT_NE(sequence, nullptr);
  const hldb::Variable *const t = hldb::findByName<hldb::Variable>("t", checker->getVariables());
  ASSERT_NE(t, nullptr);
  const hldb::Assignment *const assignment = findAssignment(checker, t);
  ASSERT_NE(assignment, nullptr);
  EXPECT_FALSE(assignment->getBlocking());
  const hldb::FuncCall *const call = assignment->getRhs<hldb::FuncCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("triggered"));
  const hldb::SequenceInst *const prefix = call->getPrefix<hldb::SequenceInst>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getSequenceDecl(), sequence);
}

// IEEE 1800-2023 Sec 17.2: "Modules, interfaces, programs, and packages shall not be declared inside
// checkers." The syntax of a checker has no such item.
TEST_F(CheckerAutomaticVariableTest, ReportsDesignElementsDeclaredInChecker) {
  EXPECT_NE(findEvent(EventType::ParseError, 38, 2), nullptr) << "module";
  EXPECT_NE(findEvent(EventType::ParseError, 41, 2), nullptr) << "interface";
  EXPECT_NE(findEvent(EventType::ParseError, 44, 2), nullptr) << "program";
  EXPECT_NE(findEvent(EventType::ParseError, 47, 2), nullptr) << "package";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
