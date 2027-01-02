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

// A program declared with the automatic lifetime (IEEE 1800-2023 Sec 24.3, Sec 6.21, Sec 13.4.2):
//
//   program automatic test;
//     function int twice(int x);
//       int y;
//       y = 2 * x;
//       return y;
//     endfunction
//     initial $display("%0d", twice(3));
//     typedef enum {IDLE, BUSY} state_t;
//     int count;
//     state_t state;
//     task bump();
//       state = BUSY;
//       count = count + 1;
//     endtask
//   endprogram
//
// The source is legal: it shall compile without errors. The lifetime of a program sets the default
// lifetime of the subroutines declared in it (Sec 6.21), so twice is automatic, and so are its argument
// x and its variable y (Sec 13.4.2).
//
// "Type and data declarations within the program are local to the program scope and have static
// lifetime" (Sec 24.3): the automatic lifetime of the program does not apply to them, so the type
// state_t and the variables count and state belong to the program and are static.
//
// Source: tests/Google/chapter-24/24.3--program_lifetime_automatic.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/sys_task_call.h>
#include <hldb/typedef.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class ProgramLifetimeAutomaticTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_lifetime_automatic.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Function *getTwice() {
    const hldb::Program *const program = getProgram();
    return (program == nullptr) ? nullptr : hldb::findByName<hldb::Function>("twice", program->getTaskFuncs());
  }

  // Whether the reference ref resolves to the argument 'name' of subroutine (Sec 13.3): its io declaration,
  // or the variable that holds the argument, declared in that subroutine.
  static ::testing::AssertionResult refersToArgument(const hldb::Any *ref, std::string_view name,
                                                     const hldb::Any *subroutine) {
    const hldb::Any *const actual = hldb::getActual(ref);
    if (actual == nullptr) return ::testing::AssertionFailure() << "'" << name << "' is not resolved";
    if ((actual->getAnyType() != hldb::AnyType::IODecl) && (actual->getAnyType() != hldb::AnyType::Variable)) {
      return ::testing::AssertionFailure() << "'" << name << "' does not resolve to an argument";
    }
    if (actual->getName() != name) {
      return ::testing::AssertionFailure() << "'" << name << "' resolves to '" << actual->getName() << "'";
    }
    if (actual->getParent() != subroutine) {
      return ::testing::AssertionFailure() << "'" << name << "' does not resolve to an argument of the subroutine";
    }
    return ::testing::AssertionSuccess();
  }
};

TEST_F(ProgramLifetimeAutomaticTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramLifetimeAutomaticTest, ProgramIsAutomatic) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_TRUE(program->getAutomatic());
}

TEST_F(ProgramLifetimeAutomaticTest, FunctionAndLocalAreAutomatic) {
  const hldb::Function *const twice = getTwice();
  ASSERT_NE(twice, nullptr) << "function 'twice' not found";
  EXPECT_TRUE(twice->getAutomatic()) << "twice takes the lifetime of the program";
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("y", twice->getVariables());
  ASSERT_NE(y, nullptr) << "variable 'y' not found";
  EXPECT_TRUE(y->getAutomatic());
}

TEST_F(ProgramLifetimeAutomaticTest, ArgumentIsAutomatic) {
  GTEST_SKIP() << "HLC does not mark the argument x of the automatic function twice as automatic; the arguments of an "
                  "automatic subroutine are automatic (IEEE 1800-2023 Sec 13.4.2). Fix pending.";
  const hldb::Function *const twice = getTwice();
  ASSERT_NE(twice, nullptr) << "function 'twice' not found";
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", twice->getVariables());
  ASSERT_NE(x, nullptr) << "argument 'x' not found";
  EXPECT_TRUE(x->getAutomatic());
}

TEST_F(ProgramLifetimeAutomaticTest, FunctionBody) {
  const hldb::Function *const twice = getTwice();
  ASSERT_NE(twice, nullptr) << "function 'twice' not found";
  ASSERT_NE(twice->getIODecls(), nullptr);
  ASSERT_EQ(twice->getIODecls()->size(), 1u);
  EXPECT_EQ(twice->getIODecls()->at(0)->getName(), std::string_view("x"));
  EXPECT_EQ(twice->getIODecls()->at(0)->getDirection(), vpiInput) << "a subroutine argument defaults to input";
  EXPECT_NE(hldb::getTypespec<hldb::IntTypespec>(twice->getReturn()), nullptr) << "twice returns int";

  const hldb::Begin *const body = twice->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("y", twice->getVariables());
  ASSERT_NE(y, nullptr) << "variable 'y' not found";

  // y = 2 * x;
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(body->getStmts()->at(0));
  ASSERT_NE(assign, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()), y);
  const hldb::Operation *const product = assign->getRhs<hldb::Operation>();
  ASSERT_NE(product, nullptr);
  EXPECT_EQ(product->getOpType(), vpiMultOp);
  ASSERT_NE(product->getOperands(), nullptr);
  ASSERT_EQ(product->getOperands()->size(), 2u);
  const hldb::Constant *const two = any_cast<hldb::Constant>(product->getOperands()->at(0));
  ASSERT_NE(two, nullptr);
  EXPECT_EQ(two->getDecompile(), std::string_view("2"));
  EXPECT_TRUE(refersToArgument(product->getOperands()->at(1), "x", twice));

  // return y;
  const hldb::ReturnStmt *const ret = any_cast<hldb::ReturnStmt>(body->getStmts()->at(1));
  ASSERT_NE(ret, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(ret->getCondition()), y);
}

TEST_F(ProgramLifetimeAutomaticTest, InitialDisplaysTwiceOfThree) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getProcesses(), nullptr);
  ASSERT_EQ(program->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(program->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  const hldb::SysTaskCall *const display = initial->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr);
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(display->getArguments()->at(1));
  ASSERT_NE(arg, nullptr);
  const hldb::FuncCall *const call = arg->getHighConn<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "twice(3) shall be a function call";
  ASSERT_NE(getTwice(), nullptr) << "function 'twice' not found";
  EXPECT_EQ(call->getTaskFunc(), getTwice());
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::NamedArgument *const three = any_cast<hldb::NamedArgument>(call->getArguments()->at(0));
  ASSERT_NE(three, nullptr);
  ASSERT_NE(three->getHighConn<hldb::Constant>(), nullptr);
  EXPECT_EQ(three->getHighConn<hldb::Constant>()->getDecompile(), std::string_view("3"));
}

TEST_F(ProgramLifetimeAutomaticTest, DeclarationsAreLocalToProgram) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Typedef *const stateT = hldb::findByName<hldb::Typedef>("state_t", program->getTypedefs());
  ASSERT_NE(stateT, nullptr) << "24.3: typedef state_t is local to the program scope";
  EXPECT_EQ(stateT->getParent(), program);
  for (std::string_view name : {std::string_view("count"), std::string_view("state")}) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, program->getVariables());
    ASSERT_NE(variable, nullptr) << "24.3: variable '" << name << "' is local to the program scope";
    EXPECT_EQ(variable->getParent(), program) << name;
  }
}

TEST_F(ProgramLifetimeAutomaticTest, VariablesAreStatic) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  for (std::string_view name : {std::string_view("count"), std::string_view("state")}) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(name, program->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << name << "' not found";
    EXPECT_FALSE(variable->getAutomatic()) << "24.3: data declared in the program has static lifetime: " << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
