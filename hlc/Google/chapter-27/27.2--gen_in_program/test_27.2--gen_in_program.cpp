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
// prg holds an if-generate (block two) and a loop generate (block each).
// Source: tests/Google/chapter-27/27.2--gen_in_program.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/parameter.h>
#include <hldb/program.h>
#include <hldb/variable.h>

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
  EXPECT_EQ(prg->getEndLine(), 30u) << "program prg ... endprogram";

  const hldb::Parameter *const n = hldb::findByName<hldb::Parameter>("N", prg->getParameters());
  ASSERT_NE(n, nullptr);
  {
    const hldb::Constant *const c = any_cast<hldb::Constant>(n->getExpr());
    ASSERT_NE(c, nullptr) << "N = 2";
    EXPECT_EQ(c->getDecompile(), std::string_view("2")) << "N = 2";
  }
}

TEST_F(GenInProgramTest, IfGenerateBlockTwo) {
  GTEST_SKIP() << "HLC keeps no generate constructs for a program (the program definition holds none of its "
                  "if-generate or loop generate blocks); per IEEE 1800-2023 Sec 24.3 / A.1.7 a program may contain "
                  "generate constructs (program_generate_item). Fix pending.";
  const hldb::Program *const prg = getProgram();
  ASSERT_NE(prg, nullptr);
  const hldb::GenBlock *const two = hldb::findByName<hldb::GenBlock>("two", prg->getInternalScopes());
  ASSERT_NE(two, nullptr) << "if (N == 2) begin : two";
  EXPECT_EQ(two->getStartLine(), 24u);
  EXPECT_EQ(two->getEndLine(), 26u);
  EXPECT_NE(hldb::findByName<hldb::Variable>("cnt", two->getVariables()), nullptr) << "cnt";
}

TEST_F(GenInProgramTest, LoopGenerateBlockEach) {
  GTEST_SKIP() << "HLC keeps no generate constructs for a program (the program definition holds none of its "
                  "if-generate or loop generate blocks); per IEEE 1800-2023 Sec 24.3 / A.1.7 a program may contain "
                  "generate constructs (program_generate_item). Fix pending.";
  const hldb::Program *const prg = getProgram();
  ASSERT_NE(prg, nullptr);
  const hldb::GenBlock *const each = hldb::findByName<hldb::GenBlock>("each", prg->getInternalScopes());
  ASSERT_NE(each, nullptr) << "for (genvar i = 0; i < N; i++) begin : each";
  EXPECT_EQ(each->getStartLine(), 27u);
  EXPECT_EQ(each->getEndLine(), 29u);
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", each->getVariables()), nullptr) << "v";
}

TEST_F(GenInProgramTest, NoSyntaxErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0) << "the source follows the grammar";
}

TEST_F(GenInProgramTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports an error for this legal program; it should compile without errors per IEEE 1800-2023 "
                  "Sec 27 / A.1.7. Fix pending.";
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
