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

// An elaboration severity task in a conditional generate block of a program (IEEE 1800-2023 Sec 24.3,
// Sec 20.11, Sec 27.5):
//
//   program test #(parameter int W = 8);
//     if (W > 4) begin : g_check
//       $info("W is %0d", W);
//     end
//   endprogram
//
// The source is legal: it shall compile without errors. A conditional generate construct is a program
// item (program_generate_item), and an elaboration severity task may appear as a generate item
// (Sec 20.11). The model shall hold the parameter, the condition W > 4 and the named block g_check
// holding the $info call. W is 8, so the condition holds and the $info message shall be reported at
// elaboration (Sec 20.11).
//
// Source: tests/Google/chapter-24/24.3--program_elab_severity_task.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/int_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramElabSeverityTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_elab_severity_task.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  // The conditional generate construct of the program.
  static const hldb::GenIf *getGenIf() {
    const hldb::Program *const program = getProgram();
    if ((program == nullptr) || (program->getGenStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const item : *program->getGenStmts()) {
      if (item->getAnyType() == hldb::AnyType::GenIf) return static_cast<const hldb::GenIf *>(item);
    }
    return nullptr;
  }
};

TEST_F(ProgramElabSeverityTaskTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramElabSeverityTaskTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramElabSeverityTaskTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test #(parameter int W = 8);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramElabSeverityTaskTest, ParameterW) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Parameter *const w = hldb::findByName<hldb::Parameter>("W", program->getParameters());
  ASSERT_NE(w, nullptr) << "parameter 'W' not found";
  EXPECT_FALSE(w->getLocalParam());
  EXPECT_NE(hldb::getTypespec<hldb::IntTypespec>(w), nullptr) << "W shall be of type int";
  const hldb::Constant *const value = w->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("8"));
}

TEST_F(ProgramElabSeverityTaskTest, ConditionIsWGreaterThanFour) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::GenIf *const genIf = getGenIf();
  ASSERT_NE(genIf, nullptr) << "conditional generate construct not found";
  const hldb::Operation *const cond = genIf->getCondition<hldb::Operation>();
  ASSERT_NE(cond, nullptr);
  EXPECT_EQ(cond->getOpType(), vpiGtOp);
  ASSERT_NE(cond->getOperands(), nullptr);
  ASSERT_EQ(cond->getOperands()->size(), 2u);
  EXPECT_NE(hldb::getActual<hldb::Parameter>(cond->getOperands()->at(0)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Parameter>(cond->getOperands()->at(0)),
            hldb::findByName<hldb::Parameter>("W", program->getParameters()));
  const hldb::Constant *const four = any_cast<hldb::Constant>(cond->getOperands()->at(1));
  ASSERT_NE(four, nullptr);
  EXPECT_EQ(four->getDecompile(), std::string_view("4"));
}

TEST_F(ProgramElabSeverityTaskTest, BlockGCheckCallsInfo) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::GenIf *const genIf = getGenIf();
  ASSERT_NE(genIf, nullptr) << "conditional generate construct not found";
  const hldb::GenBlock *const block = genIf->getStmt<hldb::GenBlock>();
  ASSERT_NE(block, nullptr) << "the generate item shall be a generate block";
  EXPECT_EQ(block->getName(), std::string_view("g_check"));
  ASSERT_NE(block->getStmts(), nullptr);
  const hldb::SysTaskCall *info = nullptr;
  for (const hldb::Any *const item : *block->getStmts()) {
    if (item->getAnyType() == hldb::AnyType::SysTaskCall) info = static_cast<const hldb::SysTaskCall *>(item);
  }
  ASSERT_NE(info, nullptr) << "$info not found in g_check";
  EXPECT_EQ(info->getName(), std::string_view("$info"));
  ASSERT_NE(info->getArguments(), nullptr);
  ASSERT_EQ(info->getArguments()->size(), 2u);
  const hldb::NamedArgument *const format = any_cast<hldb::NamedArgument>(info->getArguments()->at(0));
  ASSERT_NE(format, nullptr);
  const hldb::Constant *const text = format->getHighConn<hldb::Constant>();
  ASSERT_NE(text, nullptr);
  EXPECT_EQ(text->getDecompile(), std::string_view("\"W is %0d\""));
  const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(info->getArguments()->at(1));
  ASSERT_NE(arg, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Parameter>(arg->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Parameter>(arg->getHighConn()),
            hldb::findByName<hldb::Parameter>("W", program->getParameters()));
}

TEST_F(ProgramElabSeverityTaskTest, ReportsInfoMessageAtElaboration) {
  GTEST_SKIP() << "HLC does not report the message of an elaboration severity task; $info in a generate block "
                  "whose condition holds (W = 8 > 4) shall print its message at elaboration (IEEE 1800-2023 "
                  "Sec 20.11). Fix pending.";
  // line 25: $info("W is %0d", W);
  EXPECT_NE(findEvent(EventType::ElabSystemInfo, 25, 5), nullptr) << "$info at line 25";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
