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

// Tests for tests/Google/chapter-25/25.3--if_err_syntax_module_in_interface.sv
// Expected results follow IEEE 1800-2023 (25.3, 25.3.2, 25.3.3, 23.2.2, 23.3.2, 7.4.2,
// 37); they are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - ERR1: module leaf; endmodule declared inside interface bus_if -> a syntax error at 'module' (29:2),
//     because 25.3: modules can neither be declared nor instantiated in interfaces (no module_declaration
//     in non_port_interface_item)
// Not checked:
//   - Nothing else: a syntax error stops the parser, so the file holds only this one check
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_err_syntax_module_in_interface
//  19  :description: module declared inside an interface
//  20  :should_fail_because: modules can neither be declared nor instantiated in interfaces
//  21  :tags: 25.3
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: module ... endmodule nested in an interface
//  26  // Syntax error: kept alone in its own file so it does not hide other checks.
//  27
//  28  interface bus_if;
//  29    module leaf;
//  30    endmodule
//  31  endinterface
//  32
//  33  module top;
//  34    bus_if u_if();
//  35  endmodule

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

class IfErrSyntaxModuleInInterfaceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.3--if_err_syntax_module_in_interface.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: module leaf; endmodule declared inside interface bus_if
// 25.3: modules can neither be declared nor instantiated in interfaces (no module_declaration in
// non_port_interface_item).
TEST_F(IfErrSyntaxModuleInInterfaceTest, SyntaxErrorIsReported) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 29, 2), nullptr) << "a module cannot be declared in an interface";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
