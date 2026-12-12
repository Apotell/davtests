/*
 Copyright 2026 Apotell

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

// IEEE 1800-2023 Sec 6.19.4: "A cast shall be required for an expression that is assigned to an enum
// variable where the type of the expression is not equivalent to the enumeration type of the variable",
// and an enum typedef matches only itself (Sec 6.22.1 d). The rule holds wherever a value is assigned:
// a variable initializer and a parameter value (Sec 6.8, 6.20.2), a continuous assignment (Sec 10.3), a
// port connection (Sec 23.3.3: an input is assigned from its expression, an output to it), a subroutine
// argument (Sec 13.5: an input formal is assigned from the actual, an output formal to it) and a return
// value (Sec 13.4.1). The value's type is that of what it names: an enum literal, a function's return
// type, an array's element type; a conditional operator's branches are each assigned (Sec 11.4.11).
// A struct member or an array element of an enum type is an assignment target like a variable.
// Each line marked "error" in the fixture assigns a value of e1_t (or an e1_t output) where e2_t is
// expected; the line after it is the legal counterpart.
// Source: tests/Google/chapter-6/6.19.4--enum_assign_contexts_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class EnumAssignContextsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.19.4--enum_assign_contexts_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EnumAssignContextsErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0) << "the source follows the grammar";
  EXPECT_GE(stats.m_errors, 1);
}

// Sec 13.4.1: "return A;" in the e2_t function f2.
TEST_F(EnumAssignContextsErrTest, ReturnValueOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "f2", 31, 12), nullptr)
      << "6.19.4: the e1_t literal A returned from the e2_t function f2 needs a cast";
}

// Sec 6.8: "e2_t init_bad = A;".
TEST_F(EnumAssignContextsErrTest, VariableInitializerOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "init_bad"), nullptr)
      << "6.19.4: the e1_t literal A initializing the e2_t variable init_bad needs a cast";
}

// Sec 6.20.2: "localparam e2_t P_BAD = B;".
TEST_F(EnumAssignContextsErrTest, ParameterValueOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "P_BAD"), nullptr)
      << "6.19.4: the e1_t literal B as the value of the e2_t parameter P_BAD needs a cast";
}

// Sec 10.3: "assign w_bad = a;".
TEST_F(EnumAssignContextsErrTest, ContinuousAssignmentOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "w_bad", 53, 10), nullptr)
      << "6.19.4: the e1_t variable a continuously assigned to the e2_t variable w_bad needs a cast";
}

// Sec 23.3.3: "sub u_bad (.i(A), .o(o_bad));" -- i is an e2_t input, o an e1_t output.
TEST_F(EnumAssignContextsErrTest, PortConnectionsOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "i", 55, 17), nullptr)
      << "6.19.4: the e1_t literal A connected to the e2_t input port i needs a cast";
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "o", 55, 24), nullptr)
      << "6.19.4: the e1_t output port o connected to the e2_t variable o_bad needs a cast";
}

// Sec 11.4.11: "v = c ? C : A;".
TEST_F(EnumAssignContextsErrTest, ConditionalBranchOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "v", 63, 5), nullptr)
      << "6.19.4: the branch A of the conditional operator is of e1_t";
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(m, nullptr) << "module m";
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 1u) << "initial begin ... end";
  const hldb::Initial *const init = any_cast<hldb::Initial>(m->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const block = init->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr);
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_FALSE(block->getStmts()->empty());
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(block->getStmts()->at(0));
  ASSERT_NE(assign, nullptr) << "v = c ? C : A;";
  EXPECT_EQ(assign->getStartLine(), 63u);
  const hldb::Operation *const cond = assign->getRhs<hldb::Operation>();
  ASSERT_NE(cond, nullptr);
  EXPECT_EQ(cond->getOpType(), vpiConditionOp);
  ASSERT_NE(cond->getOperands(), nullptr);
  ASSERT_EQ(cond->getOperands()->size(), 3u);
  const hldb::EnumConst *const a = hldb::getActual<hldb::EnumConst>(cond->getOperands()->at(2));
  ASSERT_NE(a, nullptr) << "A";
  EXPECT_EQ(a->getName(), std::string_view("A"));
}

// Sec 13.4.1: "v = f1();" -- f1 returns e1_t.
TEST_F(EnumAssignContextsErrTest, FunctionCallReturningAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "v", 65, 5), nullptr)
      << "6.19.4: the call of f1, of the e1_t return type, assigned to the e2_t variable v needs a cast";
}

// Sec 7.4: "v = a_arr[0];" -- an element of an e1_t array.
TEST_F(EnumAssignContextsErrTest, ArrayElementOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "v", 67, 5), nullptr)
      << "6.19.4: an element of the e1_t array a_arr assigned to the e2_t variable v needs a cast";
}

// Sec 7.2: "s.f = A;" -- f is an e2_t member of the struct s.
TEST_F(EnumAssignContextsErrTest, StructMemberTargetOfAnotherEnum) {
  EXPECT_FALSE(findEvents(EventType::CompIncompatibleTypes, 69, 5).empty())
      << "6.19.4: the e1_t literal A assigned to the e2_t member s.f needs a cast";
}

// Sec 13.5: "t(A, v);" and "t(C, r);" -- x is an e2_t input, y an e2_t output, r an e1_t variable.
TEST_F(EnumAssignContextsErrTest, ArgumentsOfAnotherEnum) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "x", 70, 7), nullptr)
      << "6.19.4: the e1_t literal A passed to the e2_t input x needs a cast";
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, "y", 71, 10), nullptr)
      << "6.19.4: the e2_t output y copied to the e1_t variable r needs a cast";
}

TEST_F(EnumAssignContextsErrTest, ReportsCompIncompatibleTypes) {
  EXPECT_NE(findEvent(EventType::CompIncompatibleTypes, std::string_view("s.f"), 69, 5), nullptr)
      << "s.f at 6.19.4--enum_assign_contexts_err.sv:69";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
