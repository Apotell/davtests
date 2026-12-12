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

// IEEE 1800-2023 Sec 24.6: an anonymous program may appear in the compilation-unit scope, and its
// items share that scope's name space. Task pause (line 24) therefore belongs to the compilation
// unit, and the call pause(2) in program test (line 30) binds to it.
// Source: tests/Google/chapter-24/24.6--anonymous_program_in_unit.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/design.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/unit.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the task calls of the design.
class TaskCallCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::TaskCall *> m_calls;

 protected:
  void visitTaskCall(const hldb::TaskCall *object) override { m_calls.emplace_back(object); }
};

class AnonymousProgramInUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_in_unit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The task 'name' owned by a compilation unit of the design, or nullptr.
  static const hldb::Task *findUnitTask(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::Task *const task = hldb::findByName<hldb::Task>(name, unit->getTaskFuncs())) return task;
    }
    return nullptr;
  }

  // The task call that starts on 'line', or nullptr.
  static const hldb::TaskCall *findTaskCall(uint32_t line) {
    TaskCallCollector collector;
    collector.visit(m_design);
    for (const hldb::TaskCall *const call : collector.m_calls) {
      if (call->getStartLine() == line) return call;
    }
    return nullptr;
  }
};

TEST_F(AnonymousProgramInUnitTest, TaskBelongsToCompilationUnit) {
  const hldb::Task *const pause = findUnitTask("pause");
  ASSERT_NE(pause, nullptr) << "24.6: task pause is in the name space of the compilation unit";
  EXPECT_EQ(pause->getParent()->getAnyType(), hldb::AnyType::Unit);
  EXPECT_EQ(pause->getStartLine(), 24u);
  EXPECT_TRUE(pause->getAnonymousProgram()) << "24.6: pause is declared in an anonymous program";
  EXPECT_TRUE(pause->getAutomatic()) << "task automatic pause";
}

TEST_F(AnonymousProgramInUnitTest, CallFromProgramBindsToTask) {
  const hldb::TaskCall *const call = findTaskCall(30);
  ASSERT_NE(call, nullptr) << "call pause(2) on line 30 not found";
  EXPECT_EQ(call->getName(), std::string_view("pause"));
  ASSERT_NE(call->getTaskFunc(), nullptr) << "24.6: pause(2) resolves";
  EXPECT_EQ(call->getTaskFunc(), findUnitTask("pause")) << "24.6: pause(2) binds to the task of the anonymous program";
}

TEST_F(AnonymousProgramInUnitTest, NoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// HLC warns on every program block that programs are discouraged in favor of UVM; the warning
// names the program at its declaration.
TEST_F(AnonymousProgramInUnitTest, ProgramUsageWarning) {
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, "test", 29, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
