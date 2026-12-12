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

// IEEE 1800-2023 A.1.7: non_port_program_item includes program_generate_item ::=
// loop_generate_construct | conditional_generate_construct | generate_region |
// elaboration_severity_system_task, so a program may hold generate constructs (Sec 27). Program
// prg holds an if-generate (block two) and a loop generate (block each), kept as its generate
// statements as in a module, an initial procedure that writes two.cnt, and an elaboration severity
// task $info (Sec 20.11), kept as its system task call as in a module.
// Source: tests/Google/chapter-27/27.2--gen_in_program.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/initial.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class GenInProgramTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_in_program.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("prg", m_design->getAllPrograms());
  }
};

TEST_F(GenInProgramTest, ProgramHeader) {
  const hldb::Program *const prg = getProgram();
  ASSERT_NE(prg, nullptr) << "program prg ... endprogram";
  EXPECT_EQ(prg->getStartLine(), 23u) << "program prg ... endprogram";
  EXPECT_EQ(prg->getEndLine(), 32u) << "program prg ... endprogram";

  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", prg->getParameters());
  ASSERT_NE(n, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(n->getExpr());
    ASSERT_NE(c, nullptr) << "N = 2";
    EXPECT_EQ(c->getDecompile(), std::string_view("2")) << "N = 2";
  }
}

TEST_F(GenInProgramTest, IfGenerateBlockTwo) {
  const hldb::Program *const prg = getProgram();
  ASSERT_NE(prg, nullptr);
  ASSERT_NE(prg->getGenStmts(), nullptr);
  ASSERT_EQ(prg->getGenStmts()->size(), 2u);
  const hldb::GenIf *const gi = any_cast<hldb::GenIf>(prg->getGenStmts()->at(0));
  ASSERT_NE(gi, nullptr) << "if (N == 2)";
  const hldb::Operation *const eq = gi->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr) << "N == 2";
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", prg->getParameters());
  ASSERT_NE(n, nullptr) << "parameter int N = 2";
  EXPECT_EQ(hldb::getActual(eq->getOperands()->at(0)), n) << "N";

  const hldb::GenBlock *const two = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(two, nullptr) << "begin : two ... end";
  EXPECT_EQ(two->getName(), std::string_view("two"));
  EXPECT_EQ(two->getStartLine(), 24u);
  EXPECT_EQ(two->getEndLine(), 26u);
  EXPECT_NE(hldb::findByName<hldb::Variable>("cnt", two->getVariables()), nullptr) << "cnt";
}

TEST_F(GenInProgramTest, LoopGenerateBlockEach) {
  const hldb::Program *const prg = getProgram();
  ASSERT_NE(prg, nullptr);
  ASSERT_NE(prg->getGenStmts(), nullptr);
  ASSERT_EQ(prg->getGenStmts()->size(), 2u);
  const hldb::GenFor *const gf = any_cast<hldb::GenFor>(prg->getGenStmts()->at(1));
  ASSERT_NE(gf, nullptr) << "for (genvar i = 0; i < N; i++)";

  const hldb::GenBlock *const each = gf->getStmt<hldb::GenBlock>();
  ASSERT_NE(each, nullptr) << "begin : each ... end";
  EXPECT_EQ(each->getName(), std::string_view("each"));
  EXPECT_EQ(each->getStartLine(), 27u);
  EXPECT_EQ(each->getEndLine(), 29u);
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", each->getVariables()), nullptr) << "v";
}

// IEEE 1800-2023 Sec 27.6: a named generate block is a scope, so its names are reachable by a hierarchical
// reference through the block name.
TEST_F(GenInProgramTest, HierarchicalReferenceIntoBlockTwo) {
  const hldb::Program *const prg = getProgram();
  ASSERT_NE(prg, nullptr);
  ASSERT_NE(prg->getGenStmts(), nullptr);
  ASSERT_EQ(prg->getGenStmts()->size(), 2u);
  const hldb::GenIf *const gi = any_cast<hldb::GenIf>(prg->getGenStmts()->at(0));
  ASSERT_NE(gi, nullptr);
  const hldb::GenBlock *const two = gi->getStmt<hldb::GenBlock>();
  ASSERT_NE(two, nullptr);
  const hldb::Variable *const cnt = hldb::findByName<hldb::Variable>("cnt", two->getVariables());
  ASSERT_NE(cnt, nullptr);

  ASSERT_NE(prg->getProcesses(), nullptr);
  ASSERT_EQ(prg->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(prg->getProcesses()->at(0));
  ASSERT_NE(init, nullptr) << "initial two.cnt = 0;";
  EXPECT_EQ(init->getStartLine(), 30u);
  const hldb::Assignment *const asgn = init->getStmt<hldb::Assignment>();
  ASSERT_NE(asgn, nullptr) << "two.cnt = 0";
  const hldb::RefObj *const lhs = asgn->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "two.cnt";
  ASSERT_NE(lhs->getPathElems(), nullptr);
  ASSERT_EQ(lhs->getPathElems()->size(), 2u);
  EXPECT_EQ(hldb::getActual(lhs->getPathElems()->at(0)), two) << "two";
  EXPECT_EQ(hldb::getActual(lhs->getPathElems()->at(1)), cnt) << "cnt";
  EXPECT_EQ(hldb::getActual(lhs), cnt) << "two.cnt";
}

// IEEE 1800-2023 A.1.7: program_generate_item includes elaboration_severity_system_task; Sec 20.11: $info
// takes a format and its arguments, as $display does.
TEST_F(GenInProgramTest, ElaborationSeverityTaskInfo) {
  const hldb::Program *const prg = getProgram();
  ASSERT_NE(prg, nullptr);
  const hldb::TFCall *const info = hldb::findByName<hldb::TFCall>("$info", prg->getSysTaskCalls());
  ASSERT_NE(info, nullptr) << "$info(\"N is %0d\", N);";
  EXPECT_EQ(info->getAnyType(), hldb::AnyType::SysTaskCall);
  EXPECT_EQ(info->getStartLine(), 31u);

  ASSERT_NE(info->getArguments(), nullptr);
  ASSERT_EQ(info->getArguments()->size(), 2u) << "the format and N";
  const hldb::NamedArgument *const format = info->getArguments()->at(0);
  ASSERT_NE(format, nullptr);
  const hldb::Constant *const literal = format->getHighConn<hldb::Constant>();
  ASSERT_NE(literal, nullptr) << "\"N is %0d\"";
  EXPECT_EQ(literal->getConstType(), vpiStringConst);
  const hldb::NamedArgument *const value = info->getArguments()->at(1);
  ASSERT_NE(value, nullptr);
  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", prg->getParameters());
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(hldb::getActual(value->getHighConn()), n) << "N";
}

TEST_F(GenInProgramTest, NoSyntaxErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0) << "the source follows the grammar";
}

TEST_F(GenInProgramTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// HLC warns on every program block that programs are discouraged in favor of UVM; the warning
// names the program at its declaration.
TEST_F(GenInProgramTest, ProgramUsageWarning) {
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, "prg", 23, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
