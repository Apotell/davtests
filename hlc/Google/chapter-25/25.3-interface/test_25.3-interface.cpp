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

// Test for tests/Google/chapter-25/25.3-interface.sv (tags: 25.3)
//
//   16: interface test_bus;
//   17:   logic test_pad;
//   18: endinterface: test_bus
//   19:
//   20: module sub(test_bus iface);
//   21: endmodule
//   22:
//   23: module top;
//   24:    test_bus iface();
//   25:    sub sub (.iface);
//   26: endmodule
//
// IEEE 1800-2023:
//   - Sec 25.3: test_bus is an interface declaration with the end label
//     test_bus. "logic test_pad;" has no net type keyword, so it declares a
//     variable (Sec 6.8), of the 1-bit unsigned type logic (Sec 6.11).
//   - Sec 25.3 / 23.2.2.3: "test_bus iface" in sub's ANSI header declares an
//     interface port of the named interface type test_bus.
//   - Sec 25.3: "test_bus iface();" in top instantiates the interface.
//   - Sec 23.3.2.3: ".iface" is the implicit named port connection, the same
//     as ".iface(iface)": port iface of sub connects to top's instance iface.
//     The instance name sub may equal the module name sub: definitions live
//     in their own name space (Sec 3.13).
//   - Sec 23.3.1: top is the only module never instantiated, hence the only
//     top-level module; the interface is not a top-level module.
//
// Checked:
//   - no error is reported;
//   - the interface test_bus, its end label, and its variable test_pad of
//     scalar unsigned logic type;
//   - sub's port iface: an interface port typed by test_bus;
//   - top's interface instance iface and module instance sub, the connection
//     by name of port iface to the instance iface;
//   - top is the only top-level module.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class InterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3-interface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Interface *getTestBus() {
    return hldb::findByDefName<hldb::Interface>("test_bus", m_design->getAllInterfaces());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::RefInstance *getTopInstance(std::string_view name) {
    const hldb::Module *const top = getModule("top");
    if (top == nullptr) return nullptr;
    return hldb::findByName<hldb::RefInstance>(name, top->getRefInstances());
  }

  static const hldb::Port *getSubPort() {
    const hldb::Module *const sub = getModule("sub");
    if (sub == nullptr) return nullptr;
    return hldb::findByName<hldb::Port>("iface", sub->getPorts());
  }
};

TEST_F(InterfaceTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Lines 16-18.
TEST_F(InterfaceTest, InterfaceTestBusIsDeclared) {
  const hldb::Interface *const testBus = getTestBus();
  ASSERT_NE(testBus, nullptr);
  EXPECT_EQ(testBus->getDefName(), std::string_view("test_bus"));
  EXPECT_EQ(testBus->getEndLabel(), std::string_view("test_bus"));
}

// Line 17: "logic test_pad;" -- a variable (Sec 6.8) of scalar unsigned logic.
TEST_F(InterfaceTest, TestPadIsScalarLogicVariable) {
  const hldb::Interface *const testBus = getTestBus();
  ASSERT_NE(testBus, nullptr);
  const hldb::Variable *const testPad = hldb::findByName<hldb::Variable>("test_pad", testBus->getVariables());
  ASSERT_NE(testPad, nullptr) << "no net type keyword, so test_pad is a variable";
  EXPECT_EQ(hldb::findByName<hldb::Net>("test_pad", testBus->getNets()), nullptr)
      << "test_pad should not also be modeled as a net";
  const hldb::LogicTypespec *const type = hldb::getTypespec<hldb::LogicTypespec>(testPad);
  ASSERT_NE(type, nullptr) << "test_pad should be of type logic";
  EXPECT_TRUE(type->getRanges() == nullptr || type->getRanges()->empty()) << "logic without a range is 1 bit";
  EXPECT_FALSE(type->getSigned()) << "logic is unsigned by default (Sec 6.11)";
}

// Line 20: "module sub(test_bus iface);" -- an interface port of type test_bus.
TEST_F(InterfaceTest, SubPortIfaceIsInterfacePort) {
  const hldb::Port *const port = getSubPort();
  ASSERT_NE(port, nullptr);
  EXPECT_EQ(port->getPortType(), vpiInterfacePort);
  const hldb::InterfaceTypespec *const type = hldb::getTypespec<hldb::InterfaceTypespec>(port);
  ASSERT_NE(type, nullptr) << "the port should be typed by an interface";
  EXPECT_EQ(type->getInterface(), getTestBus());
}

// Line 24: "test_bus iface();" -- an instance of the interface test_bus.
TEST_F(InterfaceTest, TopInstantiatesTestBus) {
  const hldb::RefInstance *const iface = getTopInstance("iface");
  ASSERT_NE(iface, nullptr);
  const hldb::InterfaceTypespec *const type = hldb::getTypespec<hldb::InterfaceTypespec>(iface);
  ASSERT_NE(type, nullptr) << "iface should be an interface instance";
  EXPECT_EQ(type->getInterface(), getTestBus());
}

// Line 25: "sub sub (.iface);" -- an instance of module sub.
TEST_F(InterfaceTest, TopInstantiatesSub) {
  const hldb::RefInstance *const sub = getTopInstance("sub");
  ASSERT_NE(sub, nullptr);
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(sub);
  ASSERT_NE(type, nullptr) << "sub should be a module instance";
  EXPECT_EQ(type->getModule(), getModule("sub"));
}

// Line 25: ".iface" is ".iface(iface)" (Sec 23.3.2.3).
TEST_F(InterfaceTest, ImplicitNamedConnectionBindsPortToInstance) {
  const hldb::RefInstance *const sub = getTopInstance("sub");
  ASSERT_NE(sub, nullptr);
  ASSERT_NE(sub->getArguments(), nullptr);
  ASSERT_EQ(sub->getArguments()->size(), 1u);
  const hldb::NamedArgument *const connection = sub->getArguments()->at(0);
  ASSERT_NE(connection, nullptr);
  EXPECT_TRUE(connection->getConnByName());
  EXPECT_FALSE(connection->getWildcardConn());

  const hldb::RefObj *const low = connection->getLowConn<hldb::RefObj>();
  ASSERT_NE(low, nullptr) << "the port side should name port iface";
  EXPECT_EQ(low->getName(), std::string_view("iface"));
  const hldb::Port *const port = getSubPort();
  ASSERT_NE(port, nullptr);
  EXPECT_EQ(low->getActual(), port);

  const hldb::RefObj *const high = connection->getHighConn<hldb::RefObj>();
  ASSERT_NE(high, nullptr) << "the implied expression should name top's instance iface";
  EXPECT_EQ(high->getName(), std::string_view("iface"));
  const hldb::RefInstance *const iface = getTopInstance("iface");
  ASSERT_NE(iface, nullptr);
  EXPECT_EQ(high->getActual(), iface);
}

// Sec 23.3.1: sub is instantiated by top; top is the only top-level module.
TEST_F(InterfaceTest, TopIsTheOnlyTopLevelModule) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Module *const sub = getModule("sub");
  ASSERT_NE(sub, nullptr);
  EXPECT_TRUE(isTopLevel(top));
  EXPECT_FALSE(isTopLevel(sub));
  EXPECT_EQ(getTopLevelCount(), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
