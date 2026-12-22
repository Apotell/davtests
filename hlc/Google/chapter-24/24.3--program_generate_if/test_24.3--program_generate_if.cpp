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

// A conditional generate construct with an else branch in a program (IEEE 1800-2023 Sec 24.3, Sec 27.5):
//
//   program test #(parameter bit VERBOSE = 1);
//     if (VERBOSE) begin : g_verbose
//       initial $display("verbose");
//     end else begin : g_quiet
//       initial $display("quiet");
//     end
//   endprogram
//
// The source is legal: it shall compile without errors. The if-else generate construct is a program item
// (program_generate_item). The model holds the parameter, the condition referring to it, and both named
// branches, each with its initial procedure (the branches are kept as written: no branch is selected
// before elaboration).
//
// Source: tests/Google/chapter-24/24.3--program_generate_if.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/bit_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if_else.h>
#include <hldb/initial.h>
#include <hldb/named_argument.h>
#include <hldb/parameter.h>
#include <hldb/process_stmt.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramGenerateIfTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_generate_if.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::GenIfElse *getGenIfElse() {
    const hldb::Program *const program = getProgram();
    if ((program == nullptr) || (program->getGenStmts() == nullptr)) return nullptr;
    for (const hldb::Any *const item : *program->getGenStmts()) {
      if (item->getAnyType() == hldb::AnyType::GenIfElse) return static_cast<const hldb::GenIfElse *>(item);
    }
    return nullptr;
  }

  // Checks that a branch is the named block holding one initial procedure that displays the text.
  static void expectBranch(const hldb::GenBlock *block, std::string_view name, std::string_view text) {
    if (block == nullptr) {
      ADD_FAILURE() << "branch " << name << " not found";
      return;
    }
    EXPECT_EQ(block->getName(), name);
    const hldb::Initial *initial = nullptr;
    if (block->getProcesses() != nullptr) {
      for (const hldb::Process *const item : *block->getProcesses()) {
        if (item->getAnyType() == hldb::AnyType::Initial) initial = static_cast<const hldb::Initial *>(item);
      }
    }
    if (initial == nullptr) {
      ADD_FAILURE() << "initial procedure not found in " << name;
      return;
    }
    const hldb::SysTaskCall *const call = initial->getStmt<hldb::SysTaskCall>();
    if ((call == nullptr) || (call->getArguments() == nullptr) || (call->getArguments()->size() != 1u)) {
      ADD_FAILURE() << "the initial procedure of " << name << " shall call $display with one argument";
      return;
    }
    EXPECT_EQ(call->getName(), std::string_view("$display"));
    const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(call->getArguments()->at(0));
    const hldb::Constant *const value = (arg == nullptr) ? nullptr : arg->getHighConn<hldb::Constant>();
    if (value == nullptr) {
      ADD_FAILURE() << "the argument in " << name << " shall be a string";
      return;
    }
    EXPECT_EQ(value->getDecompile(), text);
  }
};

TEST_F(ProgramGenerateIfTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramGenerateIfTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramGenerateIfTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test #(parameter bit VERBOSE = 1);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramGenerateIfTest, ParameterVerbose) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Parameter *const verbose = hldb::findByName<hldb::Parameter>("VERBOSE", program->getParameters());
  ASSERT_NE(verbose, nullptr) << "parameter 'VERBOSE' not found";
  EXPECT_FALSE(verbose->getLocalParam());
  EXPECT_NE(hldb::getTypespec<hldb::BitTypespec>(verbose), nullptr) << "VERBOSE shall be of type bit";
  const hldb::Constant *const value = verbose->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("1"));
}

TEST_F(ProgramGenerateIfTest, ConditionIsVerbose) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::GenIfElse *const genIf = getGenIfElse();
  ASSERT_NE(genIf, nullptr) << "if-else generate construct not found";
  EXPECT_NE(hldb::getActual<hldb::Parameter>(genIf->getCondition()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Parameter>(genIf->getCondition()),
            hldb::findByName<hldb::Parameter>("VERBOSE", program->getParameters()));
}

TEST_F(ProgramGenerateIfTest, Branches) {
  const hldb::GenIfElse *const genIf = getGenIfElse();
  ASSERT_NE(genIf, nullptr) << "if-else generate construct not found";
  expectBranch(genIf->getStmt<hldb::GenBlock>(), "g_verbose", "\"verbose\"");
  expectBranch(genIf->getElseStmt<hldb::GenBlock>(), "g_quiet", "\"quiet\"");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
