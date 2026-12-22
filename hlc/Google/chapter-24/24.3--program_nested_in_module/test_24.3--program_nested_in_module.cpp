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

// Two programs nested in a module, both writing a variable of the module (IEEE 1800-2023 Sec 24.3,
// Sec 23.4):
//
//   module test;
//     int shared;
//     program p1;
//       initial shared = 1;
//     endprogram
//     program p2;
//       initial shared = 2;
//     endprogram
//   endmodule
//
// The source is legal: it shall compile without errors. A nested program sees the names of its
// enclosing scope (Sec 23.4), so shared in p1 and in p2 is the variable shared of module test.
//
// Source: tests/Google/chapter-24/24.3--program_nested_in_module.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramNestedInModuleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_nested_in_module.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule() {
    return hldb::findByDefName<hldb::Module>("test", m_design->getAllModules());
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

TEST_F(ProgramNestedInModuleTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramNestedInModuleTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 25: program p1;   line 28: program p2;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p1"), 25, 11), nullptr) << "p1 at line 25";
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p2"), 28, 11), nullptr) << "p2 at line 28";
}

TEST_F(ProgramNestedInModuleTest, ModuleHasTwoNestedPrograms) {
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  ASSERT_NE(module->getPrograms(), nullptr);
  EXPECT_EQ(module->getPrograms()->size(), 2u);
  EXPECT_NE(hldb::findByDefName<hldb::Program>("p1", module->getPrograms()), nullptr);
  EXPECT_NE(hldb::findByDefName<hldb::Program>("p2", module->getPrograms()), nullptr);
}

TEST_F(ProgramNestedInModuleTest, P1AssignsSharedOfTheModule) {
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("p1", module->getPrograms());
  ASSERT_NE(program, nullptr) << "program 'p1' shall be nested in module test";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Assignment *const assign = initials[0]->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("shared", module->getVariables()));
  const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getDecompile(), std::string_view("1"));
}

TEST_F(ProgramNestedInModuleTest, P2AssignsSharedOfTheModule) {
  const hldb::Module *const module = getModule();
  ASSERT_NE(module, nullptr) << "module 'test' not found";
  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("p2", module->getPrograms());
  ASSERT_NE(program, nullptr) << "program 'p2' shall be nested in module test";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Assignment *const assign = initials[0]->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("shared", module->getVariables()));
  const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getDecompile(), std::string_view("2"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
