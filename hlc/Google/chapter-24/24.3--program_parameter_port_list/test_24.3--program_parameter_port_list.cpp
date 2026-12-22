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

// A program with a parameter port list, instantiated with an override (IEEE 1800-2023 Sec 24.3,
// Sec 23.10.2):
//
//   program test #(parameter int W = 4) (input logic [W-1:0] d);
//     initial $display("W=%0d d=%0d", W, d);
//   endprogram
//
//   module top;
//     logic [7:0] d;
//     test #(.W(8)) t (.d(d));
//   endmodule
//
// The source is legal: it shall compile without errors. The default of W is 4; the instance t
// overrides it with 8, so in t the parameter W is 8. The input d declared logic is a net (Sec 23.2.2.3).
//
// Source: tests/Google/chapter-24/24.3--program_parameter_port_list.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/parameter.h>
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

class ProgramParameterPortListTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_parameter_port_list.hlc"}); }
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

  // The program test as declared, with its default parameter values: the one program named test that
  // is not the program the instance t is bound to, since that one carries the override W = 8. Null when
  // there is no such program, or more than one.
  static const hldb::Program *getDeclaredProgram() {
    const hldb::Program *specialized = nullptr;
    if (const hldb::RefInstance *const t = getInstance("t")) {
      if (const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(t)) {
        specialized = ts->getProgram();
      }
    }
    if (m_design->getAllPrograms() == nullptr) return nullptr;
    std::vector<const hldb::Program *> candidates;
    for (const hldb::Program *const program : *m_design->getAllPrograms()) {
      if ((program->getDefName() == std::string_view("test")) && (program != specialized)) {
        candidates.emplace_back(program);
      }
    }
    return (candidates.size() == 1u) ? candidates.front() : nullptr;
  }
};

TEST_F(ProgramParameterPortListTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramParameterPortListTest, DefaultOfWIsFour) {
  const hldb::Program *const program = getDeclaredProgram();
  ASSERT_NE(program, nullptr) << "program 'test' as declared (apart from the one instance t is bound to) not found";
  const hldb::Parameter *const W = hldb::findByName<hldb::Parameter>("W", program->getParameters());
  ASSERT_NE(W, nullptr) << "parameter 'W' not found";
  EXPECT_FALSE(W->getLocalParam());
  const hldb::Constant *const value = W->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("4"));
}

TEST_F(ProgramParameterPortListTest, InputDIsANet) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 1u);
  const hldb::Port *const port = program->getPorts()->at(0);
  EXPECT_EQ(port->getDirection(), vpiInput);
  const hldb::Net *const d = hldb::findByName<hldb::Net>("d", program->getNets());
  ASSERT_NE(d, nullptr) << "input logic d shall be a net";
  EXPECT_EQ(hldb::getActual<hldb::Net>(port->getLowConn()), d);
}

TEST_F(ProgramParameterPortListTest, InstanceOverridesWWithEight) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::RefInstance *const t = getInstance("t");
  ASSERT_NE(t, nullptr) << "instance 't' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(t);
  ASSERT_NE(ts, nullptr) << "instance 't' shall be an instance of a program";
  const hldb::Program *const program = ts->getProgram();
  ASSERT_NE(program, nullptr) << "instance 't' shall be bound to program test";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
  const hldb::Parameter *const W = hldb::findByName<hldb::Parameter>("W", program->getParameters());
  ASSERT_NE(W, nullptr) << "parameter 'W' not found";
  const hldb::Constant *const value = W->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("8")) << "W is 8 in the instance t";
  ASSERT_NE(t->getArguments(), nullptr);
  ASSERT_EQ(t->getArguments()->size(), 1u);
  const hldb::NamedArgument *const arg = t->getArguments()->at(0);
  EXPECT_TRUE(arg->getConnByName());
  EXPECT_NE(hldb::getActual<hldb::Variable>(arg->getHighConn()), nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(arg->getHighConn()),
            hldb::findByName<hldb::Variable>("d", module->getVariables()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
