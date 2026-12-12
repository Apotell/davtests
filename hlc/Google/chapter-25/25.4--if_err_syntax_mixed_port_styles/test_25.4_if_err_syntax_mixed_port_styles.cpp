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

// Tests for tests/Google/chapter-25/25.4--if_err_syntax_mixed_port_styles.sv
// Expected results follow IEEE 1800-2023 (25.4, 25.6, 25.7, 25.7.2-25.7.4, 23.2.2, 37); they
// are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - ERR1: 'input logic b;' in the body of an ANSI-header interface -> a syntax error at 'input' (29:2),
//     because Syntax 25-1: the body of an ANSI header holds non_port_interface_items only
// Not checked:
//   - Nothing else: the file holds only this one check
//
// Source under test (line numbers match the .sv file):
//  17  /*
//  18  :name: if_err_syntax_mixed_port_styles
//  19  :description: ANSI port header combined with a port declaration in the body
//  20  :should_fail_because: an ANSI-style header cannot be combined with port declarations in the body
//  21  :tags: 25.4
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: input logic b; in the body of an ANSI-header interface
//  26  // Syntax error: kept alone in its own file so it does not hide other checks.
//  27
//  28  interface bus_if(input logic a);
//  29    input logic b;
//  30  endinterface
//  31
//  32  module top;
//  33    logic a;
//  34    bus_if u_if(a);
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

class IfErrSyntaxMixedPortStylesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.4--if_err_syntax_mixed_port_styles.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: interface bus_if(input logic a); input logic b; endinterface
TEST_F(IfErrSyntaxMixedPortStylesTest, BodyPortDeclarationIsRejected) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 29, 2), nullptr)
      << "a port declaration in the body of an ANSI-header interface";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
