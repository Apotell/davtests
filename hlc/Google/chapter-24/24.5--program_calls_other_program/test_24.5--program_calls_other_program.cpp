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

// A program calling a function declared in another program (IEEE 1800-2023 Sec 24.5):
//
//   module top;
//     program p1;
//       function int value();
//         return 3;
//       endfunction
//     endprogram
//     program p2;
//       initial $display("%0d", p1.value());
//     endprogram
//   endmodule
//
// The source is legal: a program may call subroutines declared in other programs (Sec 24.5), so it shall
// compile without errors. p1.value() calls the function value of program p1.
//
// Source: tests/Google/chapter-24/24.5--program_calls_other_program.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/program.h>
#include <hldb/return_stmt.h>
#include <hldb/sys_task_call.h>
#include <hldb/tf_call.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramCallsOtherProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.5--program_calls_other_program.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Program *getNested(std::string_view name) {
    const hldb::Module *const module = getTop();
    return (module == nullptr) ? nullptr : hldb::findByDefName<hldb::Program>(name, module->getPrograms());
  }

  // The initial procedures of the program, in source order.
  template <typename T> static std::vector<const hldb::Initial *> getInitials(const T *scope) {
    std::vector<const hldb::Initial *> initials;
    if ((scope == nullptr) || (scope->getProcesses() == nullptr)) return initials;
    for (const hldb::Process *const process : *scope->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial)
        initials.emplace_back(static_cast<const hldb::Initial *>(process));
    }
    return initials;
  }
};

TEST_F(ProgramCallsOtherProgramTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramCallsOtherProgramTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program p1;   line 29: program p2;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p1"), 24, 11), nullptr) << "p1 at line 24";
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p2"), 29, 11), nullptr) << "p2 at line 29";
}

TEST_F(ProgramCallsOtherProgramTest, FunctionValueOfP1Returns3) {
  const hldb::Program *const p1 = getNested("p1");
  ASSERT_NE(p1, nullptr) << "program 'p1' shall be nested in module top";
  const hldb::Function *const value = hldb::findByName<hldb::Function>("value", p1->getTaskFuncs());
  ASSERT_NE(value, nullptr) << "function 'value' not found";
  const hldb::ReturnStmt *const ret = value->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr);
  const hldb::Constant *const three = ret->getCondition<hldb::Constant>();
  ASSERT_NE(three, nullptr);
  EXPECT_EQ(three->getDecompile(), std::string_view("3"));
}

TEST_F(ProgramCallsOtherProgramTest, P2CallsTheFunctionOfP1) {
  const hldb::Program *const p1 = getNested("p1");
  ASSERT_NE(p1, nullptr) << "program 'p1' not found";
  const hldb::Program *const p2 = getNested("p2");
  ASSERT_NE(p2, nullptr) << "program 'p2' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(p2);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::SysTaskCall *const display = initials[0]->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "initial shall call $display";
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  const hldb::TFCall *const call = display->getArguments()->at(1)->getHighConn<hldb::TFCall>();
  ASSERT_NE(call, nullptr) << "the second argument shall be a call";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("value", p1->getTaskFuncs()))
      << "p1.value() shall call the function value of program p1";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
