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

// Tests for tests/YosysTestSuite/errors/syntax_err12.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: An interface port declared with a default value.
// Checked:
//   - 23.2.2.4: line 5, 'iface x = 1'b0' -- a default is allowed only for an input port:
//     CompIllegalPortInitializer
//   - 25.3: interface iface exists
//   - 25.3: port x of module a is an interface port of type iface
//
// Source under test (line numbers match the .v file):
//    1  interface iface;
//    2  endinterface
//    3
//    4  module a (
//    5    iface x = 1'b0
//    6  );
//    7  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/port.h>
#include <hldb/typespec.h>

namespace hlc {

class YosysTestSuiteSyntaxErr12Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "syntax_err12.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// 23.2.2.4: line 5, 'iface x = 1'b0' -- "Defaults can be specified only for input ports and only in ANSI style
// declarations"
TEST_F(YosysTestSuiteSyntaxErr12Test, ReportsCompIllegalPortInitializer) {
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("x"), 5, 13), nullptr)
      << "23.2.2.4: x is an interface port and cannot have a default";
}

// 25.3: lines 1-2, 'interface iface; endinterface'
TEST_F(YosysTestSuiteSyntaxErr12Test, InterfaceIface) {
  EXPECT_NE(hldb::findByDefName<hldb::Interface>("iface", m_design->getAllInterfaces()), nullptr)
      << "25.3: interface 'iface' not found";
}

// 25.3: line 5, 'iface x' -- an ANSI port whose type is the interface iface
TEST_F(YosysTestSuiteSyntaxErr12Test, PortXIsAnInterfacePort) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("a", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "23.2: module 'a' not found";
  ASSERT_NE(module->getPorts(), nullptr) << "23.2.2: module 'a' has no port";
  ASSERT_EQ(module->getPorts()->size(), 1u) << "23.2.2: one port";
  const hldb::Port *const port = module->getPorts()->at(0);
  EXPECT_EQ(port->getName(), std::string_view("x")) << "23.2.2: the port is x";
  ASSERT_NE(port->getTypespec(), nullptr) << "25.3: x has no type";
  const hldb::Typespec *const typespec = port->getTypespec()->getActual();
  ASSERT_NE(typespec, nullptr) << "25.3: the type of x is unbound";
  EXPECT_EQ(typespec->getAnyType(), hldb::AnyType::InterfaceTypespec) << "25.3: x is an interface port";
  EXPECT_EQ(hldb::getDefName(typespec), std::string_view("iface")) << "25.3: x is of interface iface";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
