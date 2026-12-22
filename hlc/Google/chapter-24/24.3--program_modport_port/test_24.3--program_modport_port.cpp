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

// A program with an interface port restricted to a modport (IEEE 1800-2023 Sec 24.3, Sec 25.5):
//
//   interface bus_if;
//     logic req;
//     logic gnt;
//     modport tb (output req, input gnt);
//   endinterface
//
//   program test (bus_if.tb bus);
//     initial bus.req = 1'b1;
//   endprogram
//
//   module top;
//     bus_if b ();
//     test t (.bus(b.tb));
//   endmodule
//
// The source is legal: it shall compile without errors. The port bus has the interface type bus_if
// with the modport tb, so bus.req names the variable req of bus_if (Sec 25.5). The instance t connects
// the port bus to the modport tb of the interface instance b.
//
// Source: tests/Google/chapter-24/24.3--program_modport_port.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/program_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramModportPortTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_modport_port.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Interface *getInterface() {
    return hldb::findByDefName<hldb::Interface>("bus_if", m_design->getAllInterfaces());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::RefInstance *getInstance(std::string_view name) {
    const hldb::Module *const module = getTop();
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, module->getRefInstances());
  }

  // The initial procedures of the program, in source order.
  template <typename T> static std::vector<const hldb::Initial *> getInitials(const T *scope) {
    std::vector<const hldb::Initial *> initials;
    if ((scope == nullptr) || (scope->getProcesses() == nullptr)) return initials;
    for (const hldb::Process *const process : *scope->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial)
        initials.emplace_back(static_cast<const hldb::Initial *>(process));
    }
    return initials;
  }
};

TEST_F(ProgramModportPortTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramModportPortTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramModportPortTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 29: program test (bus_if.tb bus);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 29, 9), nullptr)
      << "test at line 29";
}

TEST_F(ProgramModportPortTest, PortBusHasTheModportType) {
  const hldb::Interface *const bus_if = getInterface();
  ASSERT_NE(bus_if, nullptr) << "interface 'bus_if' not found";
  const hldb::Modport *const tb = hldb::findByName<hldb::Modport>("tb", bus_if->getModports());
  ASSERT_NE(tb, nullptr) << "modport 'tb' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 1u);
  const hldb::Port *const bus = program->getPorts()->at(0);
  EXPECT_EQ(bus->getName(), std::string_view("bus"));
  const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(bus);
  ASSERT_NE(ts, nullptr) << "port bus shall have an interface type";
  EXPECT_EQ(ts->getModport(), tb);
  EXPECT_EQ(ts->getInterface(), bus_if);
}

TEST_F(ProgramModportPortTest, InitialAssignsTheReqOfTheInterface) {
  const hldb::Interface *const bus_if = getInterface();
  ASSERT_NE(bus_if, nullptr) << "interface 'bus_if' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const std::vector<const hldb::Initial *> initials = getInitials(program);
  ASSERT_EQ(initials.size(), 1u);
  const hldb::Assignment *const assign = initials[0]->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr)
      << "bus.req shall be the variable req of bus_if";
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("req", bus_if->getVariables()))
      << "bus.req shall be the variable req of bus_if";
  const hldb::Constant *const rhs = assign->getRhs<hldb::Constant>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getDecompile(), std::string_view("1'b1"));
}

TEST_F(ProgramModportPortTest, InstanceConnectsBusToTheModport) {
  const hldb::Interface *const bus_if = getInterface();
  ASSERT_NE(bus_if, nullptr) << "interface 'bus_if' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::RefInstance *const t = getInstance("t");
  ASSERT_NE(t, nullptr) << "instance 't' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(t);
  ASSERT_NE(ts, nullptr) << "instance 't' shall be an instance of a program";
  EXPECT_EQ(ts->getProgram(), program);
  ASSERT_NE(t->getArguments(), nullptr);
  ASSERT_EQ(t->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg = t->getArguments()->at(0);
  EXPECT_TRUE(arg->getConnByName());
  EXPECT_EQ(hldb::getActual<hldb::Port>(arg->getLowConn()), program->getPorts()->at(0));
  EXPECT_NE(hldb::getActual<hldb::Modport>(arg->getHighConn()), nullptr)
      << "b.tb shall be the modport tb of the interface instance b";
  EXPECT_EQ(hldb::getActual<hldb::Modport>(arg->getHighConn()),
            hldb::findByName<hldb::Modport>("tb", bus_if->getModports()))
      << "b.tb shall be the modport tb of the interface instance b";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
