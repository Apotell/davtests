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

// Tests for tests/Google/chapter-25/25.3--if_err_instantiation.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.3.2, 25.3.3, 23.2.2, 23.3.2, 7.4.2,
// 37); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - ERR1: bus_if u(.*) in m1 where no rst exists -> CompImplicitPortConnectionUndeclared naming rst at
//     40:12 (23.3.2.4: .* needs a matching name for every port)
//   - ERR2: one_if u(clk, extra) -> CompTooManyPortConnections naming u at 46:17 (more connections than
//     ports)
//   - ERR3: one_if u(.clock(clk)) -> CompUnknownPort naming clock at 52:13
//   - ERR4: second instance named u in m4 -> CompDuplicateDeclaration naming u at 59:10
//   - ERR5: missing_if u() -> UnsupportedTypespec (unknown type) naming missing_if at 64:3
// Not checked:
//   - The diagnostic codes are HLC's choice; each test uses the code HLC defines for that rule
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_err_instantiation
//  19  :description: illegal interface instantiations
//  20  :should_fail_because: interface instance connections must match the declared ports and the interface must exist
//  21  :tags: 25.3
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: .* used but a port has no matching signal
//  26  //   ERR2: more positional connections than ports
//  27  //   ERR3: named connection to a port that does not exist
//  28  //   ERR4: two instances with the same instance name
//  29  //   ERR5: instantiation of an interface that is never declared
//  30
//  31  interface bus_if(input logic clk, input logic rst);
//  32  endinterface
//  33
//  34  interface one_if(input logic clk);
//  35  endinterface
//  36
//  37  module m1;
//  38    logic clk;
//  39    // ERR1
//  40    bus_if u(.*);
//  41  endmodule
//  42
//  43  module m2;
//  44    logic clk, extra;
//  45    // ERR2
//  46    one_if u(clk, extra);
//  47  endmodule
//  48
//  49  module m3;
//  50    logic clk;
//  51    // ERR3
//  52    one_if u(.clock(clk));
//  53  endmodule
//  54
//  55  module m4;
//  56    logic clk;
//  57    // ERR4
//  58    one_if u(clk);
//  59    one_if u(clk);
//  60  endmodule
//  61
//  62  module m5;
//  63    // ERR5
//  64    missing_if u();
//  65  endmodule
//  66
//  67  module top;
//  68    m1 u1();
//  69    m2 u2();
//  70    m3 u3();
//  71    m4 u4();
//  72    m5 u5();
//  73  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace hlc {

class IfErrInstantiationTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3--if_err_instantiation.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: bus_if u(.*); -- m1 has clk but no rst.
TEST_F(IfErrInstantiationTest, WildcardWithMissingSignalIsRejected) {
  EXPECT_NE(findEvent(EventType::CompImplicitPortConnectionUndeclared, "rst", 40, 12), nullptr)
      << ".* finds no rst to connect";
}

// ERR2: one_if u(clk, extra); -- one_if has only clk; reported at the extra connection.
TEST_F(IfErrInstantiationTest, TooManyPositionalConnectionsIsRejected) {
  EXPECT_NE(findEvent(EventType::CompTooManyPortConnections, "u", 46, 17), nullptr) << "2 connections, 1 port";
}

// ERR3: one_if u(.clock(clk)); -- one_if has no port named clock.
TEST_F(IfErrInstantiationTest, UnknownNamedPortIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUnknownPort, "clock", 52, 13), nullptr) << "one_if has no port clock";
}

// ERR4: one_if u(clk); one_if u(clk); -- two instances named u in m4.
TEST_F(IfErrInstantiationTest, DuplicateInstanceNameIsRejected) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "u", 59, 10), nullptr) << "u is declared twice";
}

// ERR5: missing_if u();
TEST_F(IfErrInstantiationTest, UndeclaredInterfaceIsRejected) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "missing_if", 64, 3), nullptr) << "missing_if is never declared";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
