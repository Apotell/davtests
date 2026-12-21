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

// A program with a non-ANSI port list (IEEE 1800-2023 Sec 24.3, Sec 23.2.2.1):
//
//   program test (clk, addr, data);
//     input clk;
//     input [16:1] addr;
//     output [7:0] data;
//     initial $display("clk=%b", clk);
//   endprogram
//
//   module top;
//     logic clk;
//     logic [16:1] addr;
//     wire [7:0] data;
//     test t (clk, addr, data);
//   endmodule
//
// The source is legal: it shall compile without errors. The ports are declared in the body: clk and
// addr are inputs, data is an output. A port declared with no net type and no data type is a net of the
// default net type, wire (Sec 23.2.2.3). The instance t connects the ports by position.
//
// Source: tests/Google/chapter-24/24.3--program_nonansi_ports.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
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
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <vector>

namespace hlc {

class ProgramNonansiPortsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_nonansi_ports.hlc"}); }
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

  // The bounds of the single packed range of a net's logic type, as written.
  static void expectRange(const hldb::Net *net, std::string_view left, std::string_view right) {
    const hldb::LogicTypespec *const ts = hldb::getTypespec<hldb::LogicTypespec>(net);
    if (ts == nullptr) {
      ADD_FAILURE() << "net '" << net->getName() << "' shall have a logic type";
      return;
    }
    if ((ts->getRanges() == nullptr) || (ts->getRanges()->size() != 1u)) {
      ADD_FAILURE() << "net '" << net->getName() << "' shall have one packed range";
      return;
    }
    const hldb::Range *const range = ts->getRanges()->at(0);
    const hldb::Constant *const l = range->getLeftExpr<hldb::Constant>();
    const hldb::Constant *const r = range->getRightExpr<hldb::Constant>();
    if ((l == nullptr) || (r == nullptr)) {
      ADD_FAILURE() << "net '" << net->getName() << "' shall have constant bounds";
      return;
    }
    EXPECT_EQ(l->getDecompile(), left);
    EXPECT_EQ(r->getDecompile(), right);
  }
};

TEST_F(ProgramNonansiPortsTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ProgramNonansiPortsTest, ProgramIsDeclared) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  EXPECT_EQ(program->getDefName(), std::string_view("test"));
}

TEST_F(ProgramNonansiPortsTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 23: program test (clk, addr, data);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 23, 9), nullptr)
      << "test at line 23";
}

TEST_F(ProgramNonansiPortsTest, PortsAreDeclaredInTheBody) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  ASSERT_NE(program->getPorts(), nullptr);
  ASSERT_EQ(program->getPorts()->size(), 3u);
  {
    const hldb::Port *const port = program->getPorts()->at(0);
    EXPECT_EQ(port->getName(), std::string_view("clk"));
    EXPECT_EQ(port->getDirection(), vpiInput);
    const hldb::Net *const object = hldb::findByName<hldb::Net>("clk", program->getNets());
    ASSERT_NE(object, nullptr) << "clk shall be a net";
    EXPECT_EQ(hldb::getActual<hldb::Net>(port->getLowConn()), object);
  }
  {
    const hldb::Port *const port = program->getPorts()->at(1);
    EXPECT_EQ(port->getName(), std::string_view("addr"));
    EXPECT_EQ(port->getDirection(), vpiInput);
    const hldb::Net *const object = hldb::findByName<hldb::Net>("addr", program->getNets());
    ASSERT_NE(object, nullptr) << "addr shall be a net";
    EXPECT_EQ(hldb::getActual<hldb::Net>(port->getLowConn()), object);
  }
  {
    const hldb::Port *const port = program->getPorts()->at(2);
    EXPECT_EQ(port->getName(), std::string_view("data"));
    EXPECT_EQ(port->getDirection(), vpiOutput);
    const hldb::Net *const object = hldb::findByName<hldb::Net>("data", program->getNets());
    ASSERT_NE(object, nullptr) << "data shall be a net";
    EXPECT_EQ(hldb::getActual<hldb::Net>(port->getLowConn()), object);
  }
}

TEST_F(ProgramNonansiPortsTest, PortNetsAreWires) {
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  for (std::string_view name : {"clk", "addr", "data"}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, program->getNets());
    ASSERT_NE(net, nullptr) << "net '" << name << "' not found";
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
  }
  expectRange(hldb::findByName<hldb::Net>("addr", program->getNets()), "16", "1");
  expectRange(hldb::findByName<hldb::Net>("data", program->getNets()), "7", "0");
}

TEST_F(ProgramNonansiPortsTest, InstanceConnectsByPosition) {
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'top' not found";
  const hldb::Program *const program = getProgram();
  ASSERT_NE(program, nullptr) << "program 'test' not found";
  const hldb::RefInstance *const t = getInstance("t");
  ASSERT_NE(t, nullptr) << "instance 't' not found";
  const hldb::ProgramTypespec *const ts = hldb::getTypespec<hldb::ProgramTypespec>(t);
  ASSERT_NE(ts, nullptr) << "instance 't' shall be an instance of a program";
  EXPECT_EQ(ts->getProgram(), program);
  ASSERT_NE(t->getArguments(), nullptr);
  ASSERT_EQ(t->getArguments()->size(), 3u);
  const std::vector<const hldb::Any *> actuals = {hldb::findByName<hldb::Variable>("clk", module->getVariables()),
                                                  hldb::findByName<hldb::Variable>("addr", module->getVariables()),
                                                  hldb::findByName<hldb::Net>("data", module->getNets())};
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::NamedArgument *const arg = t->getArguments()->at(i);
    EXPECT_FALSE(arg->getConnByName()) << "argument " << i;
    EXPECT_EQ(hldb::getActual<hldb::Port>(arg->getLowConn()), program->getPorts()->at(i)) << "argument " << i;
    ASSERT_NE(actuals[i], nullptr) << "argument " << i;
    EXPECT_EQ(hldb::getActual(arg->getHighConn()), actuals[i]) << "argument " << i;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
