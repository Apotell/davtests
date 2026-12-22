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

// A program instantiated twice by a module (IEEE 1800-2023 Sec 24.3):
//
//   program test (input logic a);
//     initial $display("%b", a);
//   endprogram
//
//   module top;
//     logic x;
//     logic y;
//     test t1 (.a(x));
//     test t2 (.a(y));
//   endmodule
//
// The source is legal: it shall compile without errors. Both t1 and t2 are instances of test; t1
// connects its port a to x, t2 to y. The input a declared logic is a net (Sec 23.2.2.3).
//
// Source: tests/Google/chapter-24/24.3--program_two_instances.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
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

#include <vector>

namespace hlc {

class ProgramTwoInstancesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_two_instances.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Program *getProgram() {
    return hldb::findByDefName<hldb::Program>("test", m_design->getAllPrograms());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  static const hldb::RefInstance *getInstance(std::string_view name) {
    const hldb::Module *const module = getTop();
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, module->getRefInstances());
  }
};

TEST_F(ProgramTwoInstancesTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramTwoInstancesTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramTwoInstancesTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test (input logic a);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramTwoInstancesTest, InputAIsANet) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 1u);
  EXPECT_EQ(program->getPorts()->at(0)->getDirection(), vpiInput);
  const hldb::Net *const a = hldb::findByName<hldb::Net>("a", program->getNets());
  ASSERT_NE(a, nullptr) << "input logic a shall be a net";
  EXPECT_EQ(hldb::getActual<hldb::Net>(program->getPorts()->at(0)->getLowConn()), a);
}

TEST_F(ProgramTwoInstancesTest, InstanceT1ConnectsAToX) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::RefInstance *const instance = getInstance("t1");
  ASSERT_NE(instance, nullptr) << "instance 't1' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(instance);
  ASSERT_NE(ts, nullptr) << "instance 't1' shall be an instance of a program";
  EXPECT_EQ(ts->getProgram(), program);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg = instance->getArguments()->at(0);
  EXPECT_TRUE(arg->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Port>(arg->getLowConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Port>(arg->getLowConn()), hldb::findByName<hldb::Port>("a", program->getPorts()));
  EXPECT_NE(hldb::getActual<hldb::Variable>(arg->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(arg->getHighConn()),
            hldb::findByName<hldb::Variable>("x", module->getVariables()));
}

TEST_F(ProgramTwoInstancesTest, InstanceT2ConnectsAToY) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::RefInstance *const instance = getInstance("t2");
  ASSERT_NE(instance, nullptr) << "instance 't2' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(instance);
  ASSERT_NE(ts, nullptr) << "instance 't2' shall be an instance of a program";
  EXPECT_EQ(ts->getProgram(), program);
  ASSERT_NE(instance->getArguments(), nullptr);
  ASSERT_EQ(instance->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg = instance->getArguments()->at(0);
  EXPECT_TRUE(arg->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Port>(arg->getLowConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Port>(arg->getLowConn()), hldb::findByName<hldb::Port>("a", program->getPorts()));
  EXPECT_NE(hldb::getActual<hldb::Variable>(arg->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(arg->getHighConn()),
            hldb::findByName<hldb::Variable>("y", module->getVariables()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
