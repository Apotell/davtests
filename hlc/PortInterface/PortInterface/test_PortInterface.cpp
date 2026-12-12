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

// Tests for tests/PortInterface/dut.sv
//
//    4  interface sim_sram_if;
//    5     int start_addr;
//    6  endinterface // sim_sram_if
//    8  module dut(sim_sram_if ss_if);
//    9     assign ss_if.start_addr = 32'h1234;
//   10  endmodule // dut
//   12  module top(output int o);
//   13     sim_sram_if u_sim_sram_if();
//   15     dut u_dut(.ss_if(u_sim_sram_if));
//   17    assign o = u_sim_sram_if.start_addr;
//   18  endmodule // top
//
// What the standard (IEEE 1800-2023) requires:
//   - 25.3: ss_if is an interface port of type sim_sram_if (23.2.2.2 interface_port_header); it has
//     no direction. ss_if.start_addr refers to the variable start_addr of that interface (25.3).
//   - 23.3: top instantiates the interface sim_sram_if (u_sim_sram_if) and the module dut (u_dut);
//     u_dut connects its port ss_if by name to the interface instance (23.3.2.2, 25.3).
//   - 23.2.2.3: o is an output with the data type int, so it is a variable; o is driven by the
//     interface instance's start_addr through a hierarchical reference (23.6).
//
// Checked (definition model, getAllModules()):
//   - CompilesWithoutErrors, SsIfIsAnInterfacePort, DutAssignsThroughTheInterfacePort,
//     TopInstantiatesInterfaceAndDut, UDutBindsSsIfToTheInterfaceInstance,
//     OIsDrivenByTheInstanceStartAddr.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/int_typespec.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PortInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PortInterface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
  static const hldb::Interface *getSimSramIf() {
    return hldb::findByDefName<hldb::Interface>("sim_sram_if", m_design->getAllInterfaces());
  }
  static const hldb::Variable *getStartAddr() {
    const hldb::Interface *const i = getSimSramIf();
    return (i == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("start_addr", i->getVariables());
  }
};

TEST_F(PortInterfaceTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(PortInterfaceTest, SsIfIsAnInterfacePort) {
  const hldb::Module *const dut = getModule("dut");
  ASSERT_NE(dut, nullptr);
  ASSERT_NE(dut->getPorts(), nullptr);
  ASSERT_EQ(dut->getPorts()->size(), 1u);
  const hldb::Port *const p = dut->getPorts()->at(0);
  EXPECT_EQ(p->getName(), std::string_view("ss_if"));
  EXPECT_EQ(p->getPortType(), vpiInterfacePort);
  const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(p);
  ASSERT_NE(ts, nullptr);
  ASSERT_NE(getSimSramIf(), nullptr);
  EXPECT_EQ(ts->getInterface(), getSimSramIf());
}

TEST_F(PortInterfaceTest, DutAssignsThroughTheInterfacePort) {
  const hldb::Module *const dut = getModule("dut");
  ASSERT_NE(dut, nullptr);
  ASSERT_NE(dut->getContAssigns(), nullptr);
  ASSERT_EQ(dut->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = dut->getContAssigns()->at(0);
  const hldb::RefObj *const lhs = any_cast<hldb::RefObj>(ca->getLhs());
  ASSERT_NE(lhs, nullptr);
  ASSERT_NE(getStartAddr(), nullptr);
  EXPECT_EQ(lhs->getActual(), getStartAddr()) << "ss_if.start_addr is the interface's start_addr";
  const hldb::Constant *const rhs = any_cast<hldb::Constant>(ca->getRhs());
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getDecompile(), std::string_view("32'h1234"));
}

TEST_F(PortInterfaceTest, TopInstantiatesInterfaceAndDut) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const ifInst = hldb::findByName<hldb::RefInstance>("u_sim_sram_if", top->getRefInstances());
  ASSERT_NE(ifInst, nullptr);
  const hldb::InterfaceTypespec *const its = hldb::getActual<hldb::InterfaceTypespec>(ifInst);
  ASSERT_NE(its, nullptr) << "u_sim_sram_if is an interface instance";
  EXPECT_EQ(its->getInterface(), getSimSramIf());

  const hldb::RefInstance *const dutInst = hldb::findByName<hldb::RefInstance>("u_dut", top->getRefInstances());
  ASSERT_NE(dutInst, nullptr);
  const hldb::ModuleTypespec *const mts = hldb::getActual<hldb::ModuleTypespec>(dutInst);
  ASSERT_NE(mts, nullptr);
  EXPECT_EQ(mts->getModule(), getModule("dut"));
}

TEST_F(PortInterfaceTest, UDutBindsSsIfToTheInterfaceInstance) {
  const hldb::Module *const top = getModule("top");
  const hldb::Module *const dut = getModule("dut");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(dut, nullptr);
  const hldb::RefInstance *const dutInst = hldb::findByName<hldb::RefInstance>("u_dut", top->getRefInstances());
  ASSERT_NE(dutInst, nullptr);
  const hldb::NamedArgument *const arg = hldb::findByName<hldb::NamedArgument>("ss_if", dutInst->getArguments());
  ASSERT_NE(arg, nullptr);
  EXPECT_TRUE(arg->getConnByName());
  EXPECT_EQ(hldb::getActual(arg->getLowConn()), hldb::findByName<hldb::Port>("ss_if", dut->getPorts()));
  EXPECT_EQ(hldb::getActual(arg->getHighConn()),
            hldb::findByName<hldb::RefInstance>("u_sim_sram_if", top->getRefInstances()));
}

TEST_F(PortInterfaceTest, OIsDrivenByTheInstanceStartAddr) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Port *const o = hldb::findByName<hldb::Port>("o", top->getPorts());
  ASSERT_NE(o, nullptr);
  EXPECT_EQ(o->getDirection(), vpiOutput);
  const hldb::Variable *const var = hldb::findByName<hldb::Variable>("o", top->getVariables());
  ASSERT_NE(var, nullptr) << "23.2.2.3: output int o is a variable";
  EXPECT_NE(hldb::getTypespec<hldb::IntTypespec>(var), nullptr) << "o is an int";
  EXPECT_EQ(hldb::getActual(o->getLowConn()), var);

  ASSERT_NE(top->getContAssigns(), nullptr);
  ASSERT_EQ(top->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const ca = top->getContAssigns()->at(0);
  EXPECT_EQ(hldb::getActual(ca->getLhs()), var);
  const hldb::RefObj *const rhs = any_cast<hldb::RefObj>(ca->getRhs());
  ASSERT_NE(rhs, nullptr);
  ASSERT_NE(getStartAddr(), nullptr);
  EXPECT_EQ(rhs->getActual(), getStartAddr()) << "u_sim_sram_if.start_addr";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
