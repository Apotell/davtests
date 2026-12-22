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

// A program with two initial procedures (IEEE 1800-2023 Sec 24.3):
//
//   program test;
//     int a;
//     int b;
//     initial a = 1;
//     initial b = 2;
//   endprogram
//
// The source is legal: it shall compile without errors. A program may contain any number of initial
// procedures; here the first assigns 1 to a and the second 2 to b.
//
// Source: tests/Google/chapter-24/24.3--program_multiple_initial.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class ProgramMultipleInitialTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_multiple_initial.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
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

TEST_F(ProgramMultipleInitialTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramMultipleInitialTest, HasTwoInitialProcedures) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 2u);

  // Each initial procedure is identified by the variable it assigns, not by its position in the model.
  const std::pair<std::string_view, std::string_view> expected[] = {{"a", "1"}, {"b", "2"}};
  for (const std::pair<std::string_view, std::string_view> &entry : expected) {
    const hldb::Variable *const variable = hldb::findByName<hldb::Variable>(entry.first, program->getVariables());
    ASSERT_NE(variable, nullptr) << "variable '" << entry.first << "' not found";
    const hldb::Assignment *assign = nullptr;
    for (const hldb::Initial *const initial : initials) {
      const hldb::Assignment *const candidate = initial->getStmt<hldb::Assignment>();
      if ((candidate != nullptr) && (hldb::getActual<hldb::Variable>(candidate->getLhs()) == variable)) {
        assign = candidate;
      }
    }
    ASSERT_NE(assign, nullptr) << "no initial procedure assigns '" << entry.first << "'";
    EXPECT_TRUE(assign->getBlocking());
    const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
    ASSERT_NE(rhs, nullptr) << entry.first << " shall be assigned a constant";
    EXPECT_EQ(rhs->getDecompile(), entry.second);
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
