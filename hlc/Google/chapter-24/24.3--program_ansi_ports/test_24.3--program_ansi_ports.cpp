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

// A program with ANSI port declarations, instantiated by a module (IEEE 1800-2023 Sec 24.3):
//
//   program test (input clk, input [16:1] addr, inout [7:0] data);
//     initial $display("addr=%0d", addr);
//   endprogram
//
//   module top;
//     logic clk;
//     logic [16:1] addr;
//     wire [7:0] data;
//     test t (.clk(clk), .addr(addr), .data(data));
//   endmodule
//
// The source is legal: it shall compile without errors. Ports declared without a net type or data type
// are nets of the default net type, wire (Sec 23.2.2.3). The instance connects every port by name
// (Sec 23.3.2.2) to the variables and the net of the module.
//
// Source: tests/Google/chapter-24/24.3--program_ansi_ports.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/program_typespec.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramAnsiPortsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_ansi_ports.hlc"}); }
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

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // Checks that a typespec is an unsigned vector with the one range [left:right]. Reports failures without
  // leaving the calling test.
  static void expectVector(const hldb::LogicTypespec *ts, std::string_view left, std::string_view right) {
    if (ts == nullptr) {
      ADD_FAILURE() << "logic vector type not found";
      return;
    }
    EXPECT_TRUE(ts->getVector());
    EXPECT_FALSE(ts->getSigned()) << "a logic vector is unsigned unless declared signed (Sec 6.11)";
    if ((ts->getRanges() == nullptr) || (ts->getRanges()->size() != 1u)) {
      ADD_FAILURE() << "the type shall have exactly one packed range";
      return;
    }
    const hldb::Range *const range = ts->getRanges()->at(0);
    const hldb::Constant *const l = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const r = range->getRightExpr<hldb::Constant>();
    if ((l == nullptr) || (r == nullptr)) {
      ADD_FAILURE() << "the range bounds shall be constants";
      return;
    }
    EXPECT_EQ(l->getDecompile(), left);
    EXPECT_EQ(r->getDecompile(), right);
  }
};

TEST_F(ProgramAnsiPortsTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramAnsiPortsTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramAnsiPortsTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test (input clk, input [16:1] addr, inout [7:0] data);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramAnsiPortsTest, PortsAreWireNetsWithTheirDirections) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 3u);
  const char *const names[] = {"clk", "addr", "data"};
  const int32_t directions[] = {vpiInput, vpiInput, vpiInout};
  for (int32_t i = 0; i < 3; ++i) {
    const hldb::Port *const port = program->getPorts()->at(i);
    EXPECT_EQ(port->getName(), std::string_view(names[i]));
    EXPECT_EQ(port->getPortIndex(), i);
    EXPECT_EQ(port->getDirection(), directions[i]);
    const hldb::Net *const net = hldb::findByName<hldb::Net>(names[i], program->getNets());
    ASSERT_NE(net, nullptr) << "net '" << names[i] << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << names[i] << " has no net type: the default net type wire applies";
    EXPECT_EQ(hldb::getActual<hldb::Net>(port->getLowConn()), net);
  }
}

TEST_F(ProgramAnsiPortsTest, PortTypes) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Net *const clk = hldb::findByName<hldb::Net>("clk", program->getNets());
  ASSERT_NE(clk, nullptr);
  const hldb::LogicTypespec *const clkType = hldb::getTypespec<hldb::LogicTypespec>(clk);
  ASSERT_NE(clkType, nullptr);
  EXPECT_TRUE(clkType->getScalar()) << "clk is a scalar";
  EXPECT_FALSE(clkType->getSigned());
  EXPECT_TRUE((clkType->getRanges() == nullptr) || clkType->getRanges()->empty()) << "clk has no range";

  const hldb::Net *const addr = hldb::findByName<hldb::Net>("addr", program->getNets());
  ASSERT_NE(addr, nullptr);
  expectVector(hldb::getTypespec<hldb::LogicTypespec>(addr), "16", "1");

  const hldb::Net *const data = hldb::findByName<hldb::Net>("data", program->getNets());
  ASSERT_NE(data, nullptr);
  expectVector(hldb::getTypespec<hldb::LogicTypespec>(data), "7", "0");
}

TEST_F(ProgramAnsiPortsTest, InitialDisplaysAddr) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Initial *const initial = getInitial();
  ASSERT_NE(initial, nullptr) << "initial procedure not found";
  const hldb::SysTaskCall *const call = initial->getStmt<hldb::SysTaskCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("$display"));
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 2u);
  const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(call->getArguments()->at(1));
  ASSERT_NE(arg, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Net>(arg->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(arg->getHighConn()), hldb::findByName<hldb::Net>("addr", program->getNets()));
}

TEST_F(ProgramAnsiPortsTest, InstanceConnectsPortsByName) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("t", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 't' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(instance);
  ASSERT_NE(ts, nullptr) << "instance 't' shall be an instance of a program";
  EXPECT_EQ(ts->getDefName(), std::string_view("test"));
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 3u);

  // .clk(clk) and .addr(addr) connect the logic variables of top, .data(data) its wire.
  const hldb::Any *const actuals[] = {hldb::findByName<hldb::Variable>("clk", top->getVariables()),
                                      hldb::findByName<hldb::Variable>("addr", top->getVariables()),
                                      hldb::findByName<hldb::Net>("data", top->getNets())};
  for (int32_t i = 0; i < 3; ++i) {
    ASSERT_NE(actuals[i], nullptr);
    const hldb::NamedArgument *const arg = any_cast<hldb::NamedArgument>(instance->getArguments()->at(i));
    ASSERT_NE(arg, nullptr);
    EXPECT_TRUE(arg->getConnByName());
    EXPECT_EQ(hldb::getActual<hldb::Port>(arg->getLowConn()), program->getPorts()->at(i));
    EXPECT_EQ(hldb::getActual(arg->getHighConn()), actuals[i]);
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
