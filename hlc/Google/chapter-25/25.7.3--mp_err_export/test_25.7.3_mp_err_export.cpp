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

// Tests for tests/Google/chapter-25/25.7.3--mp_err_export.sv
// Expected results follow IEEE 1800-2023 (25.4, 25.6, 25.7, 25.7.2-25.7.4, 23.2.2, 37); they
// are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - 25.7: a module connected to a modport with an exported subroutine shall define it, and the
//     definition shall match the export prototype:
//   - ERR1: m1 never defines Read (export at line 33, connection at line 87) -> CompMissingImplementation
//     naming Read
//   - ERR2: Put(logic [7:0]) (line 46) does not match 'export task Put(input int v)' ->
//     CompModportPrototypeMismatch naming Put
//   - ERR3: Put(int, int) (line 56) does not match the 1-argument prototype -> CompModportPrototypeMismatch
//     naming Put
//   - ERR4: u4a and u4b (lines 90-91) both export Ping without extern forkjoin (25.7.4) ->
//     CompMultiplyDefinedTaskFunc naming Ping
//   - ERR5: a task named Get (line 77) where the modport exports a function -> CompModportPrototypeMismatch
//     naming Get
// Skipped (GTEST_SKIP; the real assertions stay below the skip):
//   All five need elaboration: each module has a generic interface port, so the exporting modport (and the
//   prototype to match) is only known from the instances in top. HLC does not elaborate and reports no error.
//   - MissingExportedTaskIsRejected: 25.7, m1 does not define the exported Read.
//   - ExportTypeMismatchIsRejected: 25.7, a.Put does not exactly match the exported prototype (argument type).
//   - ExportCountMismatchIsRejected: 25.7, a.Put does not exactly match the exported prototype (argument count).
//   - DoubleExportIsRejected: 25.7.4, two modules export Ping although the interface does not declare it
//     extern forkjoin.
//   - TaskForExportedFunctionIsRejected: 25.7, a task does not match the exported function prototype.
// Not checked:
//   - Where each error is reported (the definition, the export or the instance): checked by name only
//   - The diagnostic codes are HLC's choice; each test uses the code HLC defines for the rule
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_export
//  19  :description: errors with subroutines exported through modports
//  20  :should_fail_because: exported subroutines must be defined by the connected module and match the modport prototype
//  21  :tags: 25.7.3
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: module connected to a modport that exports Read but never defines it
//  26  //   ERR2: exported prototype does not match the module definition (argument type)
//  27  //   ERR3: exported prototype does not match the module definition (argument count)
//  28  //   ERR4: two modules export the same task without extern forkjoin
//  29  //   ERR5: modport exports a function but the module defines a task with that name
//  30
//  31  // ERR1
//  32  interface if1;
//  33    modport target (export Read);
//  34    modport initiator (import task Read());
//  35  endinterface
//  36
//  37  module m1(interface a);
//  38  endmodule
//  39
//  40  // ERR2
//  41  interface if2;
//  42    modport target (export task Put(input int v));
//  43  endinterface
//  44
//  45  module m2(interface a);
// clang-format on
//  46    task a.Put(input logic [7:0] v);
//  47    endtask
//  48  endmodule
//  49
//  50  // ERR3
//  51  interface if3;
//  52    modport target (export task Put(input int v));
//  53  endinterface
//  54
//  55  module m3(interface a);
//  56    task a.Put(input int v, input int w);
//  57    endtask
//  58  endmodule
//  59
//  60  // ERR4
//  61  interface if4;
//  62    modport target (export Ping);
//  63    modport initiator (import task Ping());
//  64  endinterface
//  65
//  66  module m4(interface a);
//  67    task a.Ping();
//  68    endtask
//  69  endmodule
//  70
//  71  // ERR5
//  72  interface if5;
//  73    modport target (export function int Get());
//  74  endinterface
//  75
//  76  module m5(interface a);
//  77    task a.Get();
//  78    endtask
//  79  endmodule
//  80
//  81  module top;
//  82    if1 i1();
//  83    if2 i2();
//  84    if3 i3();
//  85    if4 i4();
//  86    if5 i5();
//  87    m1 u1(i1.target);
//  88    m2 u2(i2.target);
//  89    m3 u3(i3.target);
//  90    m4 u4a(i4.target);
//  91    m4 u4b(i4.target);
//  92    m5 u5(i5.target);
//  93  endmodule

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

class MpErrExportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7.3--mp_err_export.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: modport target (export Read); m1 u1(i1.target);
TEST_F(MpErrExportTest, MissingExportedTaskIsRejected) {
  GTEST_SKIP() << "Needs elaboration. IEEE 1800-2023 Sec 25.7: a module connected to a modport that exports a"
                  " subroutine shall define it, else an elaboration error shall occur. m1 has a generic interface"
                  " port, so only u1(i1.target) shows that Read must be defined; HLC does not elaborate.";
  EXPECT_NE(findEvent(EventType::CompMissingImplementation, "Read"), nullptr) << "m1 does not define the exported Read";
}

// ERR2: task a.Put(input logic [7:0] v);
TEST_F(MpErrExportTest, ExportTypeMismatchIsRejected) {
  GTEST_SKIP() << "Needs elaboration. IEEE 1800-2023 Sec 25.7, 6.22.1: a subroutine that does not exactly match the"
                  " exported prototype is an elaboration error (int vs logic [7:0]). m2 has a generic interface port,"
                  " so the prototype is only known from u2(i2.target); HLC does not elaborate.";
  EXPECT_NE(findEvent(EventType::CompModportPrototypeMismatch, "Put"), nullptr) << "Put takes an int";
}

// ERR3: task a.Put(input int v, input int w);
TEST_F(MpErrExportTest, ExportCountMismatchIsRejected) {
  GTEST_SKIP() << "Needs elaboration. IEEE 1800-2023 Sec 25.7: a subroutine that does not exactly match the exported"
                  " prototype is an elaboration error (two arguments vs one). m3 has a generic interface port, so"
                  " the prototype is only known from u3(i3.target); HLC does not elaborate.";
  EXPECT_NE(findEvent(EventType::CompModportPrototypeMismatch, "Put"), nullptr) << "Put takes one argument";
}

// ERR4: m4 u4a(i4.target); m4 u4b(i4.target);
TEST_F(MpErrExportTest, DoubleExportIsRejected) {
  GTEST_SKIP() << "Needs elaboration. IEEE 1800-2023 Sec 25.7.4: it is normally an error for more than one module to"
                  " export the same task name; such tasks shall be declared extern forkjoin in the interface. Only"
                  " the instances u4a and u4b, both on i4.target, show the double export; HLC does not elaborate.";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTaskFunc, "Ping"), nullptr)
      << "Ping is exported twice without extern forkjoin";
}

// ERR5: task a.Get(); for export function int Get()
TEST_F(MpErrExportTest, TaskForExportedFunctionIsRejected) {
  GTEST_SKIP() << "Needs elaboration. IEEE 1800-2023 Sec 25.7: a task does not exactly match the exported function"
                  " prototype, an elaboration error. m5 has a generic interface port, so the prototype is only known"
                  " from u5(i5.target); HLC does not elaborate.";
  EXPECT_NE(findEvent(EventType::CompModportPrototypeMismatch, "Get"), nullptr) << "Get must be a function";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
