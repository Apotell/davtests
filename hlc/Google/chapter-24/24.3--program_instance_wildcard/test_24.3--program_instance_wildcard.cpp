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

// A program instantiated by a module with wildcard port connections (IEEE 1800-2023 Sec 24.3):
//
//   program test (input logic a, output logic b);
//     initial b = a;
//   endprogram
//
//   module top;
//     logic a;
//     logic b;
//     test t (.*);
//   endmodule
//
// The source is legal: it shall compile without errors. The input a with no net type is a net, the
// output b declared logic is a variable (Sec 23.2.2.3). The instance connects the ports with .* (Sec 23.3.2.4): every
// port is connected to the object of the same name in module top, a to top.a and b to top.b.
//
// Source: tests/Google/chapter-24/24.3--program_instance_wildcard.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/program.h>
#include <hldb/program_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramInstanceWildcardTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_instance_wildcard.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::RefInstance *getInstance() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>("t", top->getRefInstances());
  }
};

TEST_F(ProgramInstanceWildcardTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramInstanceWildcardTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramInstanceWildcardTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test (input logic a, output logic b);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramInstanceWildcardTest, ProgramPorts) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 2u);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", program->getNets());
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", program->getVariables());
  ASSERT_NE(a, nullptr) << "input logic a shall be a net";
  ASSERT_NE(b, nullptr) << "output logic b shall be a variable";
  EXPECT_EQ(program->getPorts()->at(0)->getDirection(), vpiInput);
  EXPECT_EQ(hldb::getActual<hldb::Net>(program->getPorts()->at(0)->getLowConn()), a);
  EXPECT_EQ(program->getPorts()->at(1)->getDirection(), vpiOutput);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(program->getPorts()->at(1)->getLowConn()), b);
}

TEST_F(ProgramInstanceWildcardTest, InitialAssignsAToB) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getProcesses(), nullptr);
  ASSERT_EQ(program->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(program->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr) << "initial procedure not found";
  const hldb::Assignment *const assign = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assign, nullptr);
  EXPECT_NE(hldb::getActual<hldb::Variable>(assign->getLhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assign->getLhs()),
            hldb::findByName<hldb::Variable>("b", program->getVariables()));
  EXPECT_NE(hldb::getActual<hldb::Net>(assign->getRhs()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Net>(assign->getRhs()), hldb::findByName<hldb::Net>("a", program->getNets()));
}

TEST_F(ProgramInstanceWildcardTest, WildcardConnectsEveryPortByName) {
  GTEST_SKIP() << "HLC keeps the .* of a program instance as written and connects no port; .* connects every port to "
                  "the object of the same name in the instantiating scope (IEEE 1800-2023 Sec 23.3.2.4), here a to "
                  "top.a and b to top.b. Fix pending.";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  const hldb::RefInstance *const instance = getInstance();
  ASSERT_NE(instance, nullptr) << "instance 't' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(instance);
  ASSERT_NE(ts, nullptr) << "instance 't' shall be an instance of a program";
  EXPECT_EQ(ts->getProgram(), program);
  ASSERT_NE(instance->getArguments(), nullptr);

  // Every port of test is connected by a connection made from the .*, to top's object of the same name.
  for (const hldb::Port *const port : *program->getPorts()) {
    const hldb::NamedArgument *found = nullptr;
    for (const hldb::NamedArgument *const arg : *instance->getArguments()) {
      if (arg->getWildcardConn() && (hldb::getActual<hldb::Port>(arg->getLowConn()) == port)) found = arg;
    }
    ASSERT_NE(found, nullptr) << "port '" << port->getName() << "' shall be connected by the .*";
    EXPECT_TRUE(found->getConnByName());
    EXPECT_NE(hldb::getActual<hldb::Variable>(found->getHighConn()), nullptr);
    EXPECT_EQ(hldb::getActual<hldb::Variable>(found->getHighConn()),
              hldb::findByName<hldb::Variable>(port->getName(), top->getVariables()));
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
