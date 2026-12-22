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

// An initializer on an interface port (IEEE 1800-2023 Sec 23.2.2.4):
//
//   interface iface;
//   endinterface
//   module a (
//     iface x = 1'b0   // line 5
//   );
//   endmodule
//
// "It shall be illegal to initialize a port that is not a variable output port or to specify a default value for a
// port that is not an input port" (Sec 23.2.2.2, footnote of Syntax 23-4); "Defaults can be specified only for
// input ports" (Sec 23.2.2.4). An interface port is neither:
// - CompIllegalPortInitializer for x at line 5.
//
// Source: tests/Yosys/errors/syntax_err12.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface_typespec.h>
#include <hldb/module.h>
#include <hldb/port.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysSyntaxErr12VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "syntax_err12.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("a", m_design->getAllModules()); }
};

TEST_F(YosysSyntaxErr12VTest, ReportsCompIllegalPortInitializer) {
  // line 5: iface x = 1'b0
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("x"), 5, 13), nullptr)
      << "23.2.2.4: x is an interface port and cannot have a default";
}

TEST_F(YosysSyntaxErr12VTest, PortXIsAnInterfacePort) {
  // x is declared with the interface iface as its type (Sec 25.3.3).
  const hldb::Module *const module = getTop();
  ASSERT_NE(module, nullptr) << "module 'a' not found";
  ASSERT_NE(module->getPorts(), nullptr);
  ASSERT_EQ(module->getPorts()->size(), 1u);
  const hldb::Port *const port = hldb::findByName<hldb::Port>("x", module->getPorts());
  ASSERT_NE(port, nullptr) << "port 'x' not found";
  const hldb::InterfaceTypespec *const type = hldb::getTypespec<hldb::InterfaceTypespec>(port);
  ASSERT_NE(type, nullptr) << "the type of x is not an interface";
  EXPECT_EQ(type->getDefName(), std::string_view("iface"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
