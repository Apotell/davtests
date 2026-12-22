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

// Ordered parameter overrides and a signed actual on an unsigned port (IEEE 1800-2023 Sec 23.10.2,
// Sec 23.3.3.7):
//
//   (* top *)
//   module top(a, b, y1, y2, y3, y4);
//     input [3:0] a; input signed [3:0] b; output [7:0] y1, y2, y3, y4;
//     submod #(-3'sd1, -3'sd1) foo (a, b, y1, y2, y3, y4);   // line 12
//   endmodule
//   (* gentb_skip *)
//   module submod(a, b, y1, y2, y3, y4);
//     parameter c = 0; parameter [7:0] d = 0;
//     input [3:0] a, b; output [7:0] y1, y2, y3, y4;
//     assign y1 = a; assign y2 = b; assign y3 = c; assign y4 = d;
//   endmodule
//
// The file is legal. The signed b of top is connected to the unsigned port b of submod; the port
// connection is legal (Sec 23.3.3.7) but the value is no longer treated as signed, and HLC warns:
// - SignedUnsignedPortConn (warning) for b at line 12.
//
// Source: tests/Yosys/simple/hierarchy.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/attribute.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_instance.h>
#include <hldb/typespec.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysHierarchyVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "hierarchy.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(YosysHierarchyVTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(YosysHierarchyVTest, ReportsSignedUnsignedPortConn) {
  // line 12: submod #(-3'sd1, -3'sd1) foo (a, b, y1, y2, y3, y4);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("b"), 12, 34), nullptr) << "b at line 12";
}

TEST_F(YosysHierarchyVTest, ModuleAttributes) {
  // (* top *) module top; (* gentb_skip *) module submod (Sec 5.12).
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("top", top->getAttributes()), nullptr);
  const hldb::Module *const submod = getModule("submod");
  ASSERT_NE(submod, nullptr) << "module 'submod' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("gentb_skip", submod->getAttributes()), nullptr);
}

TEST_F(YosysHierarchyVTest, OrderedOverridesBindToTheParameters) {
  // line 12: submod #(-3'sd1, -3'sd1) foo (...): by position, -3'sd1 to c and -3'sd1 to d (Sec 23.10.2.1).
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("foo", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'foo' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of foo is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("submod"));
  // The overrides bind to the parameters of the definition foo is an instance of.
  const hldb::Module *const submod = type->getModule();
  ASSERT_NE(submod, nullptr) << "the type of foo names no module";
  EXPECT_EQ(submod->getDefName(), std::string_view("submod"));
  ASSERT_NE(type->getParamAssigns(), nullptr);
  ASSERT_EQ(type->getParamAssigns()->size(), 2u);
  const std::string_view formals[] = {"c", "d"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::ParamAssign *const assign = type->getParamAssigns()->at(i);
    EXPECT_FALSE(assign->getConnByName());
    const hldb::Parameter *const formal = hldb::findByName<hldb::Parameter>(formals[i], submod->getParameters());
    ASSERT_NE(formal, nullptr) << "parameter '" << formals[i] << "' not found";
    EXPECT_EQ(hldb::getActual<hldb::Parameter>(assign->getLhs()), formal) << formals[i];
    const hldb::Operation *const minus = assign->getRhs<hldb::Operation>();
    ASSERT_NE(minus, nullptr) << formals[i];
    EXPECT_EQ(minus->getOpType(), vpiMinusOp) << formals[i];
  }
}

TEST_F(YosysHierarchyVTest, PortsOfSubmod) {
  // input [3:0] a, b; output [7:0] y1, y2, y3, y4; -- b is unsigned in submod, signed in top.
  const hldb::Module *const submod = getModule("submod");
  ASSERT_NE(submod, nullptr);
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", submod->getNets());
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(hldb::getBitWidth(b).value_or(0), 4u);
  EXPECT_FALSE(hldb::getSigned(hldb::getTypespec(b)));
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Net *const topB = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(topB, nullptr);
  EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(topB)));
  for (std::string_view name : {"y1", "y2", "y3", "y4"}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, submod->getNets());
    ASSERT_NE(net, nullptr) << name;
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
