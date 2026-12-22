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

// A default clocking block in a program (IEEE 1800-2023 Sec 24.3, Clause 14):
//
//   program test (input logic clk, input logic [7:0] data, output logic valid);
//     default clocking cb @(posedge clk);
//       input data;
//       output valid;
//     endclocking
//
//     initial begin
//       @(cb);
//       cb.valid <= 1'b1;
//     end
//   endprogram
//
// The source is legal: it shall compile without errors. A clocking block is a program item (Syntax 24-1).
// Input ports with no net type are nets, the output logic port is a variable (Sec 23.2.2.3). The initial
// procedure waits for the clocking event (Sec 14.10) and drives the clockvar valid (Sec 14.16). The
// clocking event of a clocking block is an event control (Sec 37.48).
//
// Source: tests/Google/chapter-24/24.3--program_clocking_block.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/clocking_block.h>
#include <hldb/clocking_io_decl.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/initial.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramClockingBlockTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_clocking_block.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  // The (only) initial procedure of the program.
  static const hldb::Initial *getInitial() {
    const hldb::Program *const program = getProgram();
    if ((program == nullptr) || (program->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *program->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return static_cast<const hldb::Initial *>(process);
    }
    return nullptr;
  }

  static const hldb::ClockingBlock *getClocking() {
    const hldb::Program *const program = getProgram();
    return (program == nullptr) ? nullptr : program->getDefaultClocking();
  }
};

TEST_F(ProgramClockingBlockTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramClockingBlockTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramClockingBlockTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test (input logic clk, input logic [7:0] data, output logic valid);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramClockingBlockTest, PortsAndTheirObjects) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 3u);
  const hldb::Net *const clk = hldb::findByName<hldb::Net>("clk", program->getNets());
  const hldb::Net *const data = hldb::findByName<hldb::Net>("data", program->getNets());
  const hldb::Variable *const valid = hldb::findByName<hldb::Variable>("valid", program->getVariables());
  ASSERT_NE(clk, nullptr) << "input logic clk shall be a net";
  ASSERT_NE(data, nullptr) << "input logic [7:0] data shall be a net";
  ASSERT_NE(valid, nullptr) << "output logic valid shall be a variable";
  const hldb::Any *const objects[] = {clk, data, valid};
  const int32_t directions[] = {vpiInput, vpiInput, vpiOutput};
  for (int32_t i = 0; i < 3; ++i) {
    const hldb::Port *const port = program->getPorts()->at(i);
    EXPECT_EQ(port->getDirection(), directions[i]);
    EXPECT_EQ(hldb::getActual(port->getLowConn()), objects[i]);
  }
}

TEST_F(ProgramClockingBlockTest, DefaultClockingIsCb) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::ClockingBlock *const cb = getClocking();
  ASSERT_NE(cb, nullptr) << "default clocking block not found";
  EXPECT_EQ(cb->getName(), std::string_view("cb"));
  EXPECT_EQ(hldb::findByName<hldb::ClockingBlock>("cb", program->getClockingBlocks()), cb);
}

TEST_F(ProgramClockingBlockTest, ClockingEventIsPosedgeClk) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::ClockingBlock *const cb = getClocking();
  ASSERT_NE(cb, nullptr) << "default clocking block not found";
  const hldb::EventControl *const event = cb->getClockingEvent();
  ASSERT_NE(event, nullptr) << "clocking event not found";
  const hldb::Operation *const edge = event->getCondition<hldb::Operation>();
  ASSERT_NE(edge, nullptr);
  EXPECT_EQ(edge->getOpType(), vpiPosedgeOp);
  ASSERT_NE(edge->getOperands(), nullptr);
  ASSERT_EQ(edge->getOperands()->size(), 1u);
  EXPECT_NE(hldb::getActual<hldb::Net>(edge->getOperands()->at(0)), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(edge->getOperands()->at(0)),
            hldb::findByName<hldb::Net>("clk", program->getNets()));
}

TEST_F(ProgramClockingBlockTest, ClockvarsDataAndValid) {
  const hldb::ClockingBlock *const cb = getClocking();
  ASSERT_NE(cb, nullptr) << "default clocking block not found";
  const hldb::ClockingIODecl *const data = hldb::findByName<hldb::ClockingIODecl>("data", cb->getClockingIODecls());
  const hldb::ClockingIODecl *const valid = hldb::findByName<hldb::ClockingIODecl>("valid", cb->getClockingIODecls());
  ASSERT_NE(data, nullptr) << "clockvar 'data' not found";
  ASSERT_NE(valid, nullptr) << "clockvar 'valid' not found";
  EXPECT_EQ(data->getDirection(), vpiInput);
  EXPECT_EQ(valid->getDirection(), vpiOutput);
}

TEST_F(ProgramClockingBlockTest, InitialWaitsForCbAndDrivesValid) {
  const hldb::ClockingBlock *const cb = getClocking();
  ASSERT_NE(cb, nullptr) << "default clocking block not found";
  const hldb::Initial *const initial = getInitial();
  ASSERT_NE(initial, nullptr) << "initial procedure not found";
  const hldb::Begin *const block = initial->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr);
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 2u);

  // @(cb);
  const hldb::EventControl *const wait = any_cast<hldb::EventControl>(block->getStmts()->at(0));
  ASSERT_NE(wait, nullptr) << "the first statement shall be an event control";
  EXPECT_EQ(hldb::getActual<hldb::ClockingBlock>(wait->getCondition()), cb);

  // cb.valid <= 1'b1;
  const hldb::Assignment *const drive = any_cast<hldb::Assignment>(block->getStmts()->at(1));
  ASSERT_NE(drive, nullptr) << "the second statement shall be an assignment";
  EXPECT_FALSE(drive->getBlocking()) << "a clockvar is driven with a nonblocking assignment (Sec 14.16)";
  const hldb::RefObj *const lhs = drive->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_NE(hldb::getActual<hldb::ClockingIODecl>(lhs), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::ClockingIODecl>(lhs),
            hldb::findByName<hldb::ClockingIODecl>("valid", cb->getClockingIODecls()));
  ASSERT_NE(lhs->getPathElems(), nullptr);
  ASSERT_EQ(lhs->getPathElems()->size(), 2u);
  EXPECT_EQ(hldb::getActual<hldb::ClockingBlock>(lhs->getPathElems()->at(0)), cb);
  const hldb::Constant *const one = drive->getRhs<hldb::Constant>();
  ASSERT_NE(one, nullptr);
  EXPECT_EQ(one->getDecompile(), std::string_view("1'b1"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
