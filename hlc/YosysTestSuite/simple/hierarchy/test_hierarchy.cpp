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

// Tests for tests/YosysTestSuite/simple/hierarchy.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: ordered parameter overrides, and a signed actual connected to an unsigned port.
// Checked:
//   - The file compiles without errors
//   - 'submod #(-3'sd1, -3'sd1) foo (a, b, y1, y2, y3, y4);' (line 12) connects the signed b of top to the
//     unsigned port b of submod; the connection is legal (23.3.3.8) but the value is no longer signed, and HLC
//     warns: SignedUnsignedPortConn, at b
//   - (* top *) and (* gentb_skip *) belong to the module declarations they precede (5.12)
//   - The two ordered overrides of foo bind by position to the parameters c and d of submod (23.10.2.1)
//   - The ports of submod: b is a 4-bit unsigned net there, signed in top; y1 to y4 are 8-bit nets
//
// Source under test (line numbers match the .v file):
//    1
//    2  (* top *)
//    3  module top(a, b, y1, y2, y3, y4);
//    4  input [3:0] a;
//    5  input signed [3:0] b;
//    6  output [7:0] y1, y2, y3, y4;
//    7
//    8  // this version triggers a bug in Icarus Verilog
//    9  // submod #(-3'sd1, 3'b111 + 3'b001) foo (a, b, y1, y2, y3, y4);
//   10
//   11  // this version is handled correctly by Icarus Verilog
//   12  submod #(-3'sd1, -3'sd1) foo (a, b, y1, y2, y3, y4);
//   13
//   14  endmodule
//   15
//   16  (* gentb_skip *)
//   17  module submod(a, b, y1, y2, y3, y4);
//   18  parameter c = 0;
//   19  parameter [7:0] d = 0;
//   20  input [3:0] a, b;
//   21  output [7:0] y1, y2, y3, y4;
//   22  assign y1 = a;
//   23  assign y2 = b;
//   24  assign y3 = c;
//   25  assign y4 = d;
//   26  endmodule
//   27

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
#include <hldb/vpi_user.h>

namespace hlc {

class YosysTestSuiteHierarchyVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "hierarchy.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// The file is legal; the only diagnostic is the warning checked below.
TEST_F(YosysTestSuiteHierarchyVTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// 23.3.3.8: line 12, 'submod #(-3'sd1, -3'sd1) foo (a, b, y1, y2, y3, y4);' -- b is signed in top only.
TEST_F(YosysTestSuiteHierarchyVTest, ReportsSignedUnsignedPortConn) {
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("b"), 12, 34), nullptr)
      << "23.3.3.8: the signed b of top is connected to the unsigned port b of submod";
}

// 5.12: '(* top *) module top' and '(* gentb_skip *) module submod' -- each attribute belongs to the
// module declaration it precedes.
TEST_F(YosysTestSuiteHierarchyVTest, ModuleAttributes) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("top", top->getAttributes()), nullptr)
      << "5.12: the attribute top belongs to module top";
  const hldb::Module *const submod = getModule("submod");
  ASSERT_NE(submod, nullptr) << "module 'submod' not found";
  EXPECT_NE(hldb::findByName<hldb::Attribute>("gentb_skip", submod->getAttributes()), nullptr)
      << "5.12: the attribute gentb_skip belongs to module submod";
}

// 23.10.2.1: line 12, 'submod #(-3'sd1, -3'sd1) foo (...);' -- by position, the first value overrides c
// and the second d.
TEST_F(YosysTestSuiteHierarchyVTest, OrderedOverridesBindToTheParameters) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  const hldb::RefInstance *const instance = hldb::findByName<hldb::RefInstance>("foo", top->getRefInstances());
  ASSERT_NE(instance, nullptr) << "instance 'foo' not found";
  const hldb::ModuleTypespec *const type = hldb::getTypespec<hldb::ModuleTypespec>(instance);
  ASSERT_NE(type, nullptr) << "the type of foo is not a module";
  EXPECT_EQ(type->getDefName(), std::string_view("submod")) << "23.3.2: foo is an instance of submod";
  // The overrides bind to the parameters of the definition foo is an instance of.
  const hldb::Module *const submod = type->getModule();
  ASSERT_NE(submod, nullptr) << "the type of foo names no module";
  EXPECT_EQ(submod->getDefName(), std::string_view("submod"));
  ASSERT_NE(type->getParamAssigns(), nullptr);
  ASSERT_EQ(type->getParamAssigns()->size(), 2u) << "23.10.2.1: two ordered overrides";
  const std::string_view formals[] = {"c", "d"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::ParamAssign *const assign = type->getParamAssigns()->at(i);
    EXPECT_FALSE(assign->getConnByName()) << "23.10.2.1: override " << i << " is by position";
    const hldb::Parameter *const formal = hldb::findByName<hldb::Parameter>(formals[i], submod->getParameters());
    ASSERT_NE(formal, nullptr) << "parameter '" << formals[i] << "' not found";
    EXPECT_EQ(hldb::getActual<hldb::Parameter>(assign->getLhs()), formal)
        << "23.10.2.1: override " << i << " binds to the parameter " << formals[i] << " of submod";
    const hldb::Operation *const minus = assign->getRhs<hldb::Operation>();
    ASSERT_NE(minus, nullptr) << formals[i];
    EXPECT_EQ(minus->getOpType(), vpiMinusOp) << "11.4.3: the value -3'sd1 given to " << formals[i];
  }
}

// 23.2.2.3: lines 20-21, 'input [3:0] a, b; output [7:0] y1, y2, y3, y4;' -- b is unsigned in submod, and
// 'input signed [3:0] b;' (line 5) makes it signed in top.
TEST_F(YosysTestSuiteHierarchyVTest, PortsOfSubmod) {
  const hldb::Module *const submod = getModule("submod");
  ASSERT_NE(submod, nullptr) << "module 'submod' not found";
  const hldb::Net *const b = hldb::findByName<hldb::Net>("b", submod->getNets());
  ASSERT_NE(b, nullptr) << "23.2.2.3: the port b of submod is a net";
  EXPECT_EQ(hldb::getBitWidth(b).value_or(0), 4u) << "6.9.1: b of submod is [3:0]";
  EXPECT_FALSE(hldb::getSigned(hldb::getTypespec(b))) << "6.9.1: b of submod is declared without signed";
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "module 'top' not found";
  const hldb::Net *const topB = hldb::findByName<hldb::Net>("b", top->getNets());
  ASSERT_NE(topB, nullptr) << "23.2.2.3: the port b of top is a net";
  EXPECT_TRUE(hldb::getSigned(hldb::getTypespec(topB))) << "6.9.1: b of top is declared signed";
  for (std::string_view name : {"y1", "y2", "y3", "y4"}) {
    const hldb::Net *const net = hldb::findByName<hldb::Net>(name, submod->getNets());
    ASSERT_NE(net, nullptr) << name;
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 8u) << "6.9.1: " << name << " is [7:0]";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
