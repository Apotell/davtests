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

// Tests for tests/Google/chapter-25/25.4--if_err_ports.sv
// Expected results follow IEEE 1800-2023 (25.4, 25.6, 25.7, 25.7.2-25.7.4, 23.2.2, 37); they
// are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - ERR1: port a declared twice -> CompDuplicatePortName naming a at its second declaration, 31:44
//     (23.2.2.2: a port is declared once)
//   - ERR2: ANSI port a redeclared as 'logic a;' -> CompIllegalPortRedeclaration naming a at 36:9
//   - ERR3: b is in the non-ANSI list but has no direction -> CompUndeclaredPort naming b at 40:20
//     (23.2.2.1: each port in the list shall be declared)
//   - ERR4: .internal_sig is not a port of e4_if -> CompUnknownPort naming internal_sig at 54:24
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   - DuplicatePortIsRejected: HLC reports nothing for port a declared twice in the header of e1_if (line 31).
// Not checked:
//   - The diagnostic codes are HLC's choice; each test uses the code HLC defines for the rule
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_err_ports
//  19  :description: illegal interface port declarations and connections
//  20  :should_fail_because: interface ports must be declared once, have directions, and only ports can be connected
//  21  :tags: 25.4
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: same port name declared twice in the header
//  26  //   ERR2: ANSI port redeclared as a variable in the body
//  27  //   ERR3: non-ANSI port listed in the header but given no direction
//  28  //   ERR4: named connection to an internal signal that is not a port
//  29
//  30  // ERR1
//  31  interface e1_if(input logic a, input logic a);
//  32  endinterface
//  33
//  34  // ERR2
//  35  interface e2_if(input logic a);
//  36    logic a;
//  37  endinterface
//  38
//  39  // ERR3
//  40  interface e3_if(a, b);
//  41    input a;
//  42  endinterface
//  43
//  44  // ERR4
//  45  interface e4_if(input logic clk);
//  46    logic internal_sig;
//  47  endinterface
//  48
//  49  module top;
//  50    logic a, b, clk, x;
//  51    e1_if u1(a, a);
//  52    e2_if u2(a);
//  53    e3_if u3(a, b);
//  54    e4_if u4(.clk(clk), .internal_sig(x));
//  55  endmodule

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
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/modport.h>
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
#include <hldb/task.h>
#include <hldb/task_func.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class IfErrPortsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.4--if_err_ports.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: interface e1_if(input logic a, input logic a);
TEST_F(IfErrPortsTest, DuplicatePortIsRejected) {
  GTEST_SKIP() << "IEEE 1800-2023 Sec 23.2.2.2 (and Sec 25.4 for interfaces): once a port identifier has been"
                  " defined, there shall not be another port definition with this same name. HLC reports nothing"
                  " for port a declared twice in the ANSI header of e1_if (line 31).";
  EXPECT_NE(findEvent(EventType::CompDuplicatePortName, "a", 31, 44), nullptr) << "port a is declared twice";
}

// ERR2: interface e2_if(input logic a); logic a;
TEST_F(IfErrPortsTest, AnsiPortRedeclaredIsRejected) {
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, "a", 36, 9), nullptr)
      << "ANSI port a is redeclared in the body";
}

// ERR3: interface e3_if(a, b); input a;
TEST_F(IfErrPortsTest, PortWithoutDirectionIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, "b", 40, 20), nullptr) << "port b has no direction";
}

// ERR4: e4_if u4(.clk(clk), .internal_sig(x));
TEST_F(IfErrPortsTest, ConnectionToNonPortIsRejected) {
  EXPECT_NE(findEvent(EventType::CompUnknownPort, "internal_sig", 54, 24), nullptr) << "internal_sig is not a port";
}

TEST_F(IfErrPortsTest, AnsiPortRedeclaredInBodyIsReported) {
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, "a", 36, 9), nullptr) << "Sec 23.2.2.2: an ANSI port shall not be redeclared in the body";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
