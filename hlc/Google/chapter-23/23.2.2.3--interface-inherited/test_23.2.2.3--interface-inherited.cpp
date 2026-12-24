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

// IEEE 1800-2023 Sec 23.2.2.3: "If the direction, port kind and data type are all omitted, then they
// shall be inherited from the previous port." So in "ifc.target a, b" both a and b are modport ports of
// ifc. Unpacked dimensions belong to the port that writes them.
// Source: tests/Google/chapter-23/23.2.2.3--interface-inherited.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/modport.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class InterfaceInheritedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "23.2.2.3--interface-inherited.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getIfc() {
    return hldb::findByDefName<hldb::Interface>("ifc", m_design->getAllInterfaces());
  }
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(InterfaceInheritedTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(InterfaceInheritedTest, ModportIsInherited) {
  // "module by_modport (ifc.target a, b, ...);"
  const hldb::Interface *const ifc = getIfc();
  ASSERT_NE(ifc, nullptr);
  const hldb::Modport *const target = hldb::findByName<hldb::Modport>("target", ifc->getModports());
  ASSERT_NE(target, nullptr);
  const hldb::Module *const m = getModule("by_modport");
  ASSERT_NE(m, nullptr);

  for (std::string_view name : {"a", "b"}) {
    const hldb::Port *const port = hldb::findByName<hldb::Port>(name, m->getPorts());
    ASSERT_NE(port, nullptr) << name;
    EXPECT_EQ(port->getPortType(), vpiModportPort) << name;
    EXPECT_EQ(port->getDirection(), vpiNoDirection) << name;
    ASSERT_NE(port->getTypespec(), nullptr) << name;
    const hldb::InterfaceTypespec *const type = port->getTypespec()->getActual<hldb::InterfaceTypespec>();
    ASSERT_NE(type, nullptr) << name;
    EXPECT_EQ(type->getInterface(), ifc) << name;
    EXPECT_EQ(type->getModport(), target) << name;
    EXPECT_EQ(port->getTypespec()->getDecompile(), std::string_view("ifc.target")) << name;
  }
}

TEST_F(InterfaceInheritedTest, InterfaceIsInherited) {
  // "module by_interface (ifc p, q, r[2]);": r is an array of ifc, p and q are not arrays.
  const hldb::Interface *const ifc = getIfc();
  ASSERT_NE(ifc, nullptr);
  const hldb::Module *const m = getModule("by_interface");
  ASSERT_NE(m, nullptr);

  for (std::string_view name : {"p", "q", "r"}) {
    const hldb::Port *const port = hldb::findByName<hldb::Port>(name, m->getPorts());
    ASSERT_NE(port, nullptr) << name;
    EXPECT_EQ(port->getPortType(), vpiInterfacePort) << name;
    EXPECT_EQ(port->getDirection(), vpiNoDirection) << name;
    const hldb::RefTypespec *reference = port->getTypespec();
    ASSERT_NE(reference, nullptr) << name;
    if (name == "r") {
      const hldb::ArrayTypespec *const array = reference->getActual<hldb::ArrayTypespec>();
      ASSERT_NE(array, nullptr) << name;
      reference = array->getElemTypespec();
      ASSERT_NE(reference, nullptr) << name;
    }
    const hldb::InterfaceTypespec *const type = reference->getActual<hldb::InterfaceTypespec>();
    ASSERT_NE(type, nullptr) << name;
    EXPECT_EQ(type->getInterface(), ifc) << name;
    // Only a port declared with the keyword interface is generic (Sec 25.3.3, 37.15 detail 5).
    const hldb::RefObj *const low = port->getLowConn<hldb::RefObj>();
    ASSERT_NE(low, nullptr) << name;
    EXPECT_FALSE(low->getGeneric()) << name;
  }
}

TEST_F(InterfaceInheritedTest, InterfacePortsDeclareNoNetOrVariable) {
  // An interface port is neither a net port nor a variable port (Annex A.1.3); c and d are.
  const hldb::Module *const m = getModule("by_modport");
  ASSERT_NE(m, nullptr);
  for (std::string_view name : {"a", "b"}) {
    EXPECT_EQ(hldb::findByName<hldb::Net>(name, m->getNets()), nullptr) << name;
    EXPECT_EQ(hldb::findByName<hldb::Variable>(name, m->getVariables()), nullptr) << name;
  }
}

TEST_F(InterfaceInheritedTest, NetPortsAfterInterfacePorts) {
  // "input logic c, d" starts over: an input port's kind defaults to a net, and d inherits it.
  const hldb::Module *const m = getModule("by_modport");
  ASSERT_NE(m, nullptr);
  for (std::string_view name : {"c", "d"}) {
    const hldb::Port *const port = hldb::findByName<hldb::Port>(name, m->getPorts());
    ASSERT_NE(port, nullptr) << name;
    EXPECT_EQ(port->getPortType(), vpiPort) << name;
    EXPECT_EQ(port->getDirection(), vpiInput) << name;
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, m->getNets());
    ASSERT_NE(net, nullptr) << name;
    EXPECT_EQ(net->getNetType(), vpiWire) << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
