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

// A program with a continuous assignment between its ports, instantiated in a module (IEEE 1800-2023
// Sec 24.3, Sec 24.3.2):
//
//   module m;
//     logic r;
//     wire dw1, dw2;
//     initial begin
//       r = 0;
//       #10 r = 1;
//     end
//     assign dw1 = r;
//     p p_i (dw2, dw1);
//     always @(dw2) $display("dw2 is %b", dw2);
//   endmodule
//
//   program p (output pw2, input pw1);
//     assign pw2 = pw1;
//   endprogram
//
// The source is legal: it shall compile without errors. A program may contain continuous assignments.
// The ports pw2 and pw1 have no net type and no data type, so they are nets of the default net type,
// wire (Sec 23.2.2.3). The instance p_i connects them by position: pw2 to dw2, pw1 to dw1.
//
// Source: tests/Google/chapter-24/24.3.2--program_continuous_assign.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/program_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramContinuousAssignTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3.2--program_continuous_assign.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("p", m_design->getAllPrograms());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("m", m_design->getAllModules()); }

  static const hldb::RefInstance *getInstance(std::string_view name) {
    const hldb::Module *const module = getTop();
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, module->getRefInstances());
  }
};

TEST_F(ProgramContinuousAssignTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramContinuousAssignTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 35: program p (output pw2, input pw1);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("p"), 35, 9), nullptr) << "p at line 35";
}

TEST_F(ProgramContinuousAssignTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'p' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("p"));
}

TEST_F(ProgramContinuousAssignTest, PortsAreWires) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'p' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 2u);
  EXPECT_EQ(program->getPorts()->at(0)->getName(), std::string_view("pw2"));
  EXPECT_EQ(program->getPorts()->at(0)->getDirection(), vpiOutput);
  EXPECT_EQ(program->getPorts()->at(1)->getName(), std::string_view("pw1"));
  EXPECT_EQ(program->getPorts()->at(1)->getDirection(), vpiInput);
  for (const hldb::Port *const port : *program->getPorts()) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(port->getName(), program->getNets());
    ASSERT_NE(net, nullptr) << "port '" << port->getName() << "' shall be a net";
    EXPECT_EQ(net->getNetType(), vpiWire);
    EXPECT_EQ(hldb::getActual<hldb::Net>(port->getLowConn()), net);
  }
}

TEST_F(ProgramContinuousAssignTest, ContinuousAssignDrivesPw2FromPw1) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'p' not found";
  ASSERT_NE(program->getContAssigns(), nullptr);
  ASSERT_EQ(program->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const assign = program->getContAssigns()->at(0);
  EXPECT_NE(hldb::getActual<hldb::Net>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(assign->getLhs()), hldb::findByName<hldb::Net>("pw2", program->getNets()));
  EXPECT_NE(hldb::getActual<hldb::Net>(assign->getRhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(assign->getRhs()), hldb::findByName<hldb::Net>("pw1", program->getNets()));
}

TEST_F(ProgramContinuousAssignTest, InstanceConnectsByPosition) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'm' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'p' not found";
  const hldb::RefInstance *const instance = getInstance("p_i");
  ASSERT_NE(instance, nullptr) << "instance 'p_i' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(instance);
  ASSERT_NE(ts, nullptr) << "instance 'p_i' shall be an instance of a program";
  EXPECT_EQ(ts->getProgram(), program);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 2u);
  const char *const actuals[] = {"dw2", "dw1"};
  for (size_t i = 0; i < 2u; ++i) {
    const hldb::NamedArgument *const arg = instance->getArguments()->at(i);
    EXPECT_FALSE(arg->getConnByName()) << "argument " << i;
    EXPECT_EQ(hldb::getActual<hldb::Port>(arg->getLowConn()), program->getPorts()->at(i)) << "argument " << i;
    EXPECT_NE(hldb::getActual<hldb::Net>(arg->getHighConn()), nullptr) << "argument " << i;
    EXPECT_EQ(hldb::getActual<hldb::Net>(arg->getHighConn()),
              hldb::findByName<hldb::Net>(actuals[i], module->getNets()))
        << "argument " << i;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
