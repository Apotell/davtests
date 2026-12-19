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

// IEEE 1800-2023 A.1.11 (p.1180), also Syntax 24-2 in Sec 24.6:
//   anonymous_program ::= program ; { anonymous_program_item } endprogram
//   anonymous_program_item ::= task_declaration | function_declaration | class_declaration
//     | interface_class_declaration | covergroup_declaration | class_constructor_declaration | ;
// An initial procedure is not an anonymous_program_item (it is allowed only in a named program), so
// "initial ..." in an anonymous program (line 26) does not parse.
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_initial.sv
//   24  package pkg;
//   25    program;
//   26      initial $display("x");  // ERR: initial procedure is not an anonymous_program_item
//   27    endprogram
//   28  endpackage

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AnonymousProgramErrInitialTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_initial.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The syntax error is reported at the keyword initial (line 26).
TEST_F(AnonymousProgramErrInitialTest, InitialProcedureIsASyntaxError) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 4), nullptr) << "line 26: initial in an anonymous program";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
