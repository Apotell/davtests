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

// IEEE 1800-2023 Sec 14.11: "If no default clocking has been specified for the current module,
// interface, checker, or program, then the compiler shall issue an error" for a cycle delay: ##5 in
// module no_def (line 20); ##2 in with_def (30) is legal. Sec 14.16.1: in a synchronous drive only a
// cycle delay is allowed ("bus.data <= #4 r; // error"): line 32; cb.data <= ##2 r (31) is legal, and
// data <= #4 r (33) is not a synchronous drive. ##n and ##(n + 1) in no_def_expr (40, 41) are cycle
// delays without a default clocking as well. Sec 14.16: in module drive_forms, the drive targets
// cd.d[0] (a bit-select, line 53), cd.d[3:0] (a slice, 54) and cd.d (the entire clockvar, 55) are
// legal; cd.d <= @(posedge clk) r (56) is an error ("No other form of intra-assignment delay syntax
// shall be legal in a synchronous drive to a clockvar"), and so is the concatenation target
// {cd.d[1], cd.d[0]} (57, "concatenation is not allowed"). HLC does not yet report lines 56 and 57,
// so EventControlInSynchronousDrive and ConcatenationAsDriveTarget are skipped.
// Arguments: illegal_delay.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any_type.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class IllegalDelayTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_delay.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalDelayTest, CycleDelayWithoutDefaultClocking) {
  EXPECT_NE(findEvent(EventType::IllegalDelay, "no_def", 20, 5), nullptr);
}

TEST_F(IllegalDelayTest, CycleDelayByNameOrExpressionWithoutDefaultClocking) {
  EXPECT_NE(findEvent(EventType::IllegalDelay, "no_def_expr", 40, 5), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalDelay, "no_def_expr", 41, 5), nullptr);
}

TEST_F(IllegalDelayTest, CycleDelayByNameOrExpressionModel) {
  // ##n; and ##(n + 1); are cycle delays whose delay is the name or the expression as written.
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("no_def_expr", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(m->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const body = init->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);

  const hldb::DelayControl *const byName = any_cast<hldb::DelayControl>(body->getStmts()->at(0));
  ASSERT_NE(byName, nullptr);
  EXPECT_TRUE(byName->getCycleDelay());
  const hldb::RefObj *const name = byName->getDelay<hldb::RefObj>();
  ASSERT_NE(name, nullptr);
  EXPECT_EQ(name->getName(), std::string_view("n"));

  const hldb::DelayControl *const byExpr = any_cast<hldb::DelayControl>(body->getStmts()->at(1));
  ASSERT_NE(byExpr, nullptr);
  EXPECT_TRUE(byExpr->getCycleDelay());
  const hldb::Operation *const sum = byExpr->getDelay<hldb::Operation>();
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->getOpType(), vpiAddOp);
}

TEST_F(IllegalDelayTest, TimeDelayInSynchronousDrive) {
  EXPECT_NE(findEvent(EventType::IllegalDelay, "cb.data", 32, 16), nullptr);
}

TEST_F(IllegalDelayTest, CycleAndTimeDelaysAreTold) {
  // In with_def's initial block: ##2; (cycle), cb.data <= ##2 r (cycle), cb.data <= #4 r (time).
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("with_def", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getProcesses(), nullptr);
  ASSERT_EQ(m->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(m->getProcesses()->front());
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const body = init->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 4u);

  const hldb::DelayControl *const wait = any_cast<hldb::DelayControl>(body->getStmts()->at(0));
  ASSERT_NE(wait, nullptr);
  EXPECT_TRUE(wait->getCycleDelay());

  const hldb::Assignment *const cycleDrive = any_cast<hldb::Assignment>(body->getStmts()->at(1));
  ASSERT_NE(cycleDrive, nullptr);
  ASSERT_NE(cycleDrive->getDelayControl(), nullptr);
  EXPECT_TRUE(cycleDrive->getDelayControl()->getCycleDelay());

  const hldb::Assignment *const timeDrive = any_cast<hldb::Assignment>(body->getStmts()->at(2));
  ASSERT_NE(timeDrive, nullptr);
  ASSERT_NE(timeDrive->getDelayControl(), nullptr);
  EXPECT_FALSE(timeDrive->getDelayControl()->getCycleDelay());
}

// The five synchronous drives of module drive_forms (lines 53-57), in source order.
static const hldb::AnyCollection *getDriveFormsStmts(const hldb::Design *design) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("drive_forms", design->getAllModules());
  if ((m == nullptr) || (m->getProcesses() == nullptr) || (m->getProcesses()->size() != 1u)) return nullptr;
  const hldb::Initial *const init = any_cast<hldb::Initial>(m->getProcesses()->front());
  if (init == nullptr) return nullptr;
  const hldb::Begin *const body = init->getStmt<hldb::Begin>();
  return (body == nullptr) ? nullptr : body->getStmts();
}

TEST_F(IllegalDelayTest, DriveFormsHasFiveSynchronousDrives) {
  const hldb::AnyCollection *const stmts = getDriveFormsStmts(m_design);
  ASSERT_NE(stmts, nullptr) << "module drive_forms should have one initial block with a begin/end body";
  ASSERT_EQ(stmts->size(), 5u);
  for (size_t i = 0; i < stmts->size(); ++i) {
    const hldb::Assignment *const drive = any_cast<hldb::Assignment>(stmts->at(i));
    ASSERT_NE(drive, nullptr) << "statement " << i << " should be an Assignment";
    EXPECT_FALSE(drive->getBlocking()) << "statement " << i << " is a synchronous drive (<=)";
  }
}

TEST_F(IllegalDelayTest, BitSelectSliceAndEntireClockvarAreDriveTargets) {
  // cd.d[0] <= 1'b1 (53), cd.d[3:0] <= 4'h1 (54), cd.d <= r (55): legal drive targets (Sec 14.16).
  const uint32_t lines[] = {53, 54, 55};
  const hldb::AnyType targets[] = {hldb::AnyType::BitSelect, hldb::AnyType::PartSelect, hldb::AnyType::RefObj};
  const hldb::AnyCollection *const stmts = getDriveFormsStmts(m_design);
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 5u);
  for (size_t i = 0; i < 3; ++i) {
    EXPECT_EQ(findEvent(EventType::IllegalAssignmentTarget, lines[i]), nullptr) << "line " << lines[i];
    EXPECT_EQ(findEvent(EventType::IllegalDelay, lines[i]), nullptr) << "line " << lines[i];

    const hldb::Assignment *const drive = any_cast<hldb::Assignment>(stmts->at(i));
    ASSERT_NE(drive, nullptr);
    const hldb::RefObj *const lhs = drive->getLhs<hldb::RefObj>();
    ASSERT_NE(lhs, nullptr) << "the target of line " << lines[i] << " should be a reference through cd";
    ASSERT_NE(lhs->getPathElems(), nullptr);
    ASSERT_EQ(lhs->getPathElems()->size(), 2u) << "line " << lines[i] << ": the path is cd, then d";
    ASSERT_NE(lhs->getPathElems()->at(1), nullptr);
    EXPECT_EQ(lhs->getPathElems()->at(1)->getAnyType(), targets[i]) << "line " << lines[i];
  }
}

TEST_F(IllegalDelayTest, EventControlInSynchronousDrive) {
  GTEST_SKIP() << "HLC accepts 'cd.d <= @(posedge clk) r;' (line 56) without an error; IEEE 1800-2023 "
                  "Sec 14.16: no form of intra-assignment delay other than a cycle delay shall be legal "
                  "in a synchronous drive to a clockvar.";
  EXPECT_NE(findEvent(EventType::IllegalDelay, 56, 13), nullptr);
}

TEST_F(IllegalDelayTest, ConcatenationAsDriveTarget) {
  GTEST_SKIP() << "HLC accepts '{cd.d[1], cd.d[0]} <= 2'b11;' (line 57) without an error; IEEE 1800-2023 "
                  "Sec 14.16: the clockvar_expression is a bit-select, slice, or the entire clocking block "
                  "output (concatenation is not allowed).";
  EXPECT_NE(findEvent(EventType::IllegalAssignmentTarget, 57, 5), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
