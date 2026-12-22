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

// Tests for tests/YosysTestSuite/errors/syntax_err06.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: A labeled sequential block whose closing label differs from its opening label.
// Checked:
//   - 9.3.4: line 4, 'end: label2' does not match 'begin : label1' at line 3 -- CompUnmatchedLabel
//   - 9.3.4: the initial procedure holds the labeled, empty begin-end block
//
// Source under test (line numbers match the .v file):
//    1  module a;
//    2  initial
//    3  begin : label1
//    4  end: label2
//    5  endmodule
//    6

#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/process_stmt.h>

namespace hlc {

class YosysTestSuiteSyntaxErr06Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "syntax_err06.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// 9.3.4: line 3, 'begin : label1', line 4, 'end: label2' -- "It shall be an error if the name at the end is
// different from the block name at the beginning"
TEST_F(YosysTestSuiteSyntaxErr06Test, ReportsCompUnmatchedLabel) {
  const Event *const event = findEvent(EventType::CompUnmatchedLabel, std::string_view("label1"), 3, 9);
  ASSERT_NE(event, nullptr) << "9.3.4: the end label differs from label1";
  ASSERT_GE(event->getArguments().size(), 2u);
  EXPECT_EQ(event->getArguments()[1].m_line, 4u) << "9.3.4: the closing label is at line 4";
  EXPECT_EQ(event->getArguments()[1].m_column, 6u) << "9.3.4: the closing label is at line 4";
  EXPECT_EQ(event->getArguments()[1].m_value, std::string("label2")) << "9.3.4: the closing label is label2";
}

// 9.3.4: lines 2-4, 'initial begin : label1 end: label2' -- an initial procedure whose statement is a named,
// empty sequential block
TEST_F(YosysTestSuiteSyntaxErr06Test, InitialProcessHasTheLabeledBlock) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("a", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "23.2: module 'a' not found";
  ASSERT_NE(module->getProcesses(), nullptr) << "9.2.1: module 'a' has no process";
  ASSERT_EQ(module->getProcesses()->size(), 1u) << "9.2.1: one initial procedure";
  const hldb::Process *const process = module->getProcesses()->at(0);
  EXPECT_EQ(process->getAnyType(), hldb::AnyType::Initial) << "9.2.1: the procedure is an initial procedure";
  ASSERT_NE(process->getStmt(), nullptr) << "9.2.1: initial has no statement";
  ASSERT_EQ(process->getStmt()->getAnyType(), hldb::AnyType::Begin) << "9.3.1: the statement is a begin-end block";
  const hldb::Begin *const block = process->getStmt<hldb::Begin>();
  EXPECT_EQ(block->getName(), std::string_view("label1")) << "9.3.4: the block is named label1";
  EXPECT_EQ(block->getEndLabel(), std::string_view("label2")) << "9.3.4: the end label as written";
  EXPECT_EQ(block->getStmts(), nullptr) << "9.3.1: the block is empty";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
