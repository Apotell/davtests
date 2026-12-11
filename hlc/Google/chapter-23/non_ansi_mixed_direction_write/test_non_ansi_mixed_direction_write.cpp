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

// Tests for tests/Google/chapter-23/23.2.2.1--non-ansi-mixed-direction-write.sv
//
// SOURCE (line numbers match the .sv file)
//
//   22: module mixed_direction_write({a, e});
//   23:   input a;
//   24:   output e;
//   25:   logic a;
//   26:   logic e;
//   27:   initial begin
//   28:     a = 1'b0;  // ERR: a is a variable declared as an input port
//   29:     e = 1'b1;  // legal: e is an output
//   30:   end
//   31: endmodule
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// 6.5: "A continuous assignment shall be implied when a variable is connected to an input port
// declaration. This makes assignments to a variable declared as an input port illegal."
// 23.2.2.1 Example 7: the identifiers of one port expression keep their own directions ("p contains
// both input and output directions"), so in {a, e} a is an input and e an output.
//
// WHAT IS CHECKED
//
//   AssignmentToInputPartReported  CompAssignmentToInputPort for a, at the assignment on line 28
//   OutputPartIsAVariable          e is an output variable, so the assignment on line 29 is legal;
//                                  its io decl is an output with the variable as vpiExpr
//
// WHAT IS NOT CHECKED
//
//   - Run-time values.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class NonAnsiMixedDirectionWriteTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "non_ansi_mixed_direction_write.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *findModule() {
    return (m_design == nullptr) ? nullptr
                                 : hldb::findByDefName<hldb::Module>("mixed_direction_write", m_design->getAllModules());
  }
};

TEST_F(NonAnsiMixedDirectionWriteTest, AssignmentToInputPartReported) {
  ASSERT_NE(findEvent(EventType::CompAssignmentToInputPort, "a", 28, 5), nullptr);
}

TEST_F(NonAnsiMixedDirectionWriteTest, OutputPartIsAVariable) {
  const hldb::Module *const module = findModule();
  ASSERT_NE(module, nullptr);
  const hldb::IODecl *const iodecl = hldb::findByName<hldb::IODecl>("e", module->getIODecls());
  ASSERT_NE(iodecl, nullptr);
  EXPECT_EQ(iodecl->getDirection(), vpiOutput);
  ASSERT_NE(iodecl->getExpr(), nullptr);
  EXPECT_EQ(iodecl->getExpr(), hldb::findByName<hldb::Variable>("e", module->getVariables()));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
