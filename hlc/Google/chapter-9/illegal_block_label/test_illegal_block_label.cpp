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

// IEEE 1800-2023 Sec 9.3.5: a block takes either a statement label or a block name, not both.
// A label alone (lbl3: begin ... end : lbl3) or a name alone (begin : nm) is legal. The name after
// end or join shall match the label (Sec 9.3.4, 9.3.5): lbl5: begin ... end : other5 and
// lbl6: fork ... join : other6 are illegal.
// Module end_names and the declarations after it: "It shall be an error if the name at the end is
// different from the block name at the beginning" (Sec 9.3.4), for a named block, a fork, a module, a
// function, a task, a covergroup, a clocking block, a property, a sequence, a class, an interface, a
// package, a program, a checker and a primitive.
// Module disable_label: "A statement with a label can be disabled using a disable statement" (Sec 9.3.5);
// this disable is legal.
// Module label_before_end: "A label cannot appear before the end, join, join_any, or join_none, as these
// keywords do not form a statement" (Sec 9.3.5); the syntax has no production for it.
// Arguments: illegal_block_label.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/delay_control.h>
#include <hldb/disable.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalBlockLabelTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_block_label.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalBlockLabelTest, ReportsSameLabelAndName) {
  EXPECT_NE(findEvent(EventType::IllegalBlockLabel, "lbl", 20, 24), nullptr) << "lbl: begin : lbl";
}

TEST_F(IllegalBlockLabelTest, ReportsDifferentLabelAndName) {
  EXPECT_NE(findEvent(EventType::IllegalBlockLabel, "other", 22, 25), nullptr) << "lbl2: begin : other";
}

TEST_F(IllegalBlockLabelTest, ReportsForkLabelAndName) {
  EXPECT_NE(findEvent(EventType::IllegalBlockLabel, "fk", 28, 24), nullptr) << "lbl4: fork : fk";
}

TEST_F(IllegalBlockLabelTest, ReportsEndNameDifferentFromLabel) {
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "lbl5", 30, 11), nullptr) << "lbl5: begin ... end : other5";
}

TEST_F(IllegalBlockLabelTest, ReportsJoinNameDifferentFromLabel) {
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "lbl6", 32, 11), nullptr) << "lbl6: fork ... join : other6";
}

TEST_F(IllegalBlockLabelTest, ReportsEndNameDifferentFromBlockName) {
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "blk7", 39, 19), nullptr) << "begin : blk7 ... end : other7";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "blk8", 41, 18), nullptr) << "fork : blk8 ... join : other8";
}

TEST_F(IllegalBlockLabelTest, ReportsEndNameOfModuleClassInterfaceAndPackage) {
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "end_names", 37, 1), nullptr) << "endmodule : other_names";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "c1", 59, 1), nullptr) << "endclass : c2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "i1", 62, 11), nullptr) << "endinterface : i2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "k1", 65, 1), nullptr) << "endpackage : k2";
}

TEST_F(IllegalBlockLabelTest, ReportsEndNameOfOtherDeclarations) {
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "f", 43, 17), nullptr) << "endfunction : g";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "t", 45, 8), nullptr) << "endtask : u";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "cg", 47, 14), nullptr) << "endgroup : cg2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "cb", 49, 12), nullptr) << "endclocking : cb2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "p1", 51, 12), nullptr) << "endproperty : p2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "s1", 54, 12), nullptr) << "endsequence : s2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "g1", 68, 9), nullptr) << "endprogram : g2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "h1", 71, 9), nullptr) << "endchecker : h2";
  EXPECT_NE(findEvent(EventType::UnmatchedLabel, "u1", 74, 11), nullptr) << "endprimitive : u2";
}

// Lines 85-86: 'lbl_c: #1 a = 0; disable lbl_c;' -- the disable names the labeled statement (Sec 9.3.5).
TEST_F(IllegalBlockLabelTest, DisableOfLabeledStatementBindsToStatement) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("disable_label", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const block = any_cast<hldb::Begin>(init->getStmt());
  ASSERT_NE(block, nullptr);
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 2u);
  const hldb::DelayControl *const labeled = any_cast<hldb::DelayControl>(block->getStmts()->at(0));
  ASSERT_NE(labeled, nullptr);
  EXPECT_EQ(labeled->getName(), std::string_view("lbl_c"));
  const hldb::Disable *const disable = any_cast<hldb::Disable>(block->getStmts()->at(1));
  ASSERT_NE(disable, nullptr);
  const hldb::RefObj *const target = disable->getExpr<hldb::RefObj>();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getName(), std::string_view("lbl_c"));
  EXPECT_EQ(target->getActual(), labeled);
}

TEST_F(IllegalBlockLabelTest, ReportsLabelBeforeEndAndJoin) {
  EXPECT_NE(findEvent(EventType::ParseError, 93, 11), nullptr) << "lbl_d: end";
  EXPECT_NE(findEvent(EventType::ParseError, 95, 11), nullptr) << "lbl_e: join";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
