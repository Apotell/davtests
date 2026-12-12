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

// Tests for tests/Google/chapter-25/25.7--mp_err_import.sv
// Expected results follow IEEE 1800-2023 (25.4, 25.6, 25.7, 25.7.2-25.7.4, 23.2.2, 37); they
// are not taken from any HLC log. HLC builds the definition model
// (getAllModules(), RefInstance for instances), so the tests navigate module definitions.
//
// What to check: see the CHK/ERR list in the source below.
// Checked:
//   - 25.7: the number and types of arguments in a prototype shall match the declaration, and formal
//     names shall be the same:
//   - ERR1: t1 prototype has 2 arguments, the task 1 -> CompModportPrototypeMismatch naming t1 at 46:23
//   - ERR2: f2 prototype takes string, the function int -> CompModportPrototypeMismatch naming f2 at 48:23
//   - ERR3: t3 prototype names its formal 'other', the task 'a' -> CompModportPrototypeMismatch naming t3
//     at 50:23
//   - ERR4: p.t4() uses a default argument while mp4 imports t4 by name only ->
//     CompModportImportNeedsPrototype naming t4 at the call, 57:11 (25.7: a full prototype is needed for
//     default arguments)
//   - ERR5: p.f5(1, 2) passes 2 arguments to a 1-argument function -> CompTooManyArguments naming f5 at
//     63:23
// Not checked:
//   - The diagnostic codes are HLC's choice; each test uses the code HLC defines for the rule
//
// Source under test (line numbers match the .sv file):
// clang-format off
//  17  /*
//  18  :name: mp_err_import
//  19  :description: errors with subroutines imported through modports
//  20  :should_fail_because: an import prototype must match the subroutine declaration and calls must match the prototype
//  21  :tags: 25.7
//  22  */
//  23
//  24  // Errors in this file:
//  25  //   ERR1: import prototype with a different argument count than the interface task
//  26  //   ERR2: import prototype with a different argument type than the interface function
//  27  //   ERR3: import prototype with different formal names than the declaration
//  28  //   ERR4: default argument used in a call when the modport imports by name only
//  29  //   ERR5: imported function called with too many arguments
//  30
//  31  interface bus_if;
//  32    task t1(input int a);
//  33    endtask
//  34    function int f2(int a);
// clang-format on
//  35      return a;
//  36    endfunction
//  37    task t3(input int a);
//  38    endtask
//  39    task t4(input int a = 5);
//  40    endtask
//  41    function int f5(int a);
//  42      return a;
//  43    endfunction
//  44
//  45    // ERR1
//  46    modport mp1 (import task t1(input int a, input int b));
//  47    // ERR2
//  48    modport mp2 (import function int f2(string a));
//  49    // ERR3
//  50    modport mp3 (import task t3(input int other));
//  51    modport mp4 (import t4);
//  52    modport mp5 (import f5);
//  53  endinterface
//  54
//  55  // ERR4
//  56  module m4(bus_if.mp4 p);
//  57    initial p.t4();
//  58  endmodule
//  59
//  60  // ERR5
//  61  module m5(bus_if.mp5 p);
//  62    int r;
//  63    initial r = p.f5(1, 2);
//  64  endmodule
//  65
//  66  module top;
//  67    bus_if b();
//  68    m4 u4(b);
//  69    m5 u5(b);
//  70  endmodule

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

class MpErrImportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.7--mp_err_import.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// ERR1: import task t1(input int a, input int b)
TEST_F(MpErrImportTest, ArgumentCountMismatchIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportPrototypeMismatch, "t1", 46, 23), nullptr) << "t1 has one argument";
}

// ERR2: import function int f2(string a)
TEST_F(MpErrImportTest, ArgumentTypeMismatchIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportPrototypeMismatch, "f2", 48, 23), nullptr) << "f2 takes an int";
}

// ERR3: import task t3(input int other)
TEST_F(MpErrImportTest, FormalNameMismatchIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportPrototypeMismatch, "t3", 50, 23), nullptr) << "t3 names its formal a";
}

// ERR4: modport mp4 (import t4); ... p.t4();
TEST_F(MpErrImportTest, DefaultWithoutPrototypeIsRejected) {
  EXPECT_NE(findEvent(EventType::CompModportImportNeedsPrototype, "t4", 57, 11), nullptr)
      << "a default argument needs a full prototype";
}

// ERR5: r = p.f5(1, 2);
TEST_F(MpErrImportTest, TooManyArgumentsIsRejected) {
  EXPECT_NE(findEvent(EventType::CompTooManyArguments, "f5", 63, 23), nullptr) << "f5 takes one argument";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
