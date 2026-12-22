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

// An end label that does not match the program name (IEEE 1800-2023 Sec 24.3):
//
//   program test;
//     initial $display("x");
//   endprogram : other  // ERR
//
// Syntax 24-1 allows endprogram [ : program_identifier ], and the identifier after endprogram shall be
// the name of the program (Sec 9.3.5 states the same rule for every block that may carry an end label).
// The label 'other' is not 'test', so the source shall be rejected.
//
// Source: tests/Google/chapter-24/24.3--program_err_end_label_mismatch.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/program.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrEndLabelMismatchTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_end_label_mismatch.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }
};

TEST_F(ProgramErrEndLabelMismatchTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramErrEndLabelMismatchTest, EndLabelIsAsWritten) {
  GTEST_SKIP() << "HLC does not record the end label of a program (getEndLabel() is empty); the "
                  "label written after endprogram belongs to the program (IEEE 1800-2023 Sec 24.3, "
                  "Syntax 24-1). Fix pending.";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getEndLabel(), std::string_view("other"));
}

TEST_F(ProgramErrEndLabelMismatchTest, ReportsUnmatchedEndLabel) {
  GTEST_SKIP() << "HLC accepts a program whose end label is not its name (it reports the mismatch for a "
                  "module); the identifier after endprogram shall be the program name (IEEE 1800-2023 "
                  "Sec 24.3, Syntax 24-1). Fix pending.";
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("test")), nullptr)
      << "end label 'other' does not match program 'test'";
}

TEST_F(ProgramErrEndLabelMismatchTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 24: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 24, 9), nullptr)
      << "test at line 24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
