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

// A program calling a function of the enclosing module by a hierarchical name (IEEE 1800-2023 Sec 24.5):
//
//   module top;
//     function int answer();
//       return 42;
//     endfunction
//     program p;
//       initial $display("%0d", top.answer());
//     endprogram
//   endmodule
//
// The source is legal: a program may call functions in the design (Sec 24.5), so it shall compile
// without errors. top.answer() calls the function answer of module top.
//
// Source: tests/Google/chapter-24/24.5--program_calls_module_function.sv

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

class ProgramCallsModuleFunctionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.5--program_calls_module_function.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::Program *getNestedP() {
    const hldb::Module *const owner = getTop();
    return (owner == nullptr) ? nullptr : hldb::findByDefName<hldb::Program>("p", owner->getPrograms());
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

TEST_F(ProgramCallsModuleFunctionTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramCallsModuleFunctionTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 27: program p;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p"), 27, 11), nullptr) << "p at line 27";
}

TEST_F(ProgramCallsModuleFunctionTest, ModuleFunctionReturns42) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Function *const answer = hldb::findByName<hldb::Function>("answer", module->getTaskFuncs());
  ASSERT_NE(answer, nullptr) << "function 'answer' not found";
  const hldb::ReturnStmt *const ret = answer->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr) << "answer shall return a value";
  const hldb::Constant *const value = ret->getCondition<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("42"));
}

TEST_F(ProgramCallsModuleFunctionTest, ProgramCallsTheModuleFunction) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Program *const p = getNestedP();
  ASSERT_NE(p, nullptr) << "program 'p' shall be nested in module top";
  const std::vector<const hldb::Initial *> initials = getInitials(p);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::SysTaskCall *const display = initials[0]->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(display, nullptr) << "initial shall call $display";
  ASSERT_NE(display->getArguments(), nullptr);
  ASSERT_EQ(display->getArguments()->size(), 2u);
  const hldb::TFCall *const call = display->getArguments()->at(1)->getHighConn<hldb::TFCall>();
  ASSERT_NE(call, nullptr) << "the second argument shall be a call";
  EXPECT_EQ(call->getTaskFunc(), hldb::findByName<hldb::Function>("answer", module->getTaskFuncs()))
      << "top.answer() shall call the function answer of module top";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
