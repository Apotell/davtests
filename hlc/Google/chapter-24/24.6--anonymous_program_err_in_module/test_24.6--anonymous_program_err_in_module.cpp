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

// IEEE 1800-2023 Sec 24.6 (p.779): "Anonymous programs can be used inside packages (see Clause 26) or
// compilation-unit scopes (see 3.12.1)". In the grammar (A.1.11, p.1180) anonymous_program is a package_item
// only; no module item contains it, and every program_declaration needs a program identifier (A.1.2). So
// "program;" inside a module (line 25) does not parse.
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_in_module.sv
//   24  module top;
//   25    program;  // ERR: anonymous program in a module
//   26      function int one();
//   27        return 1;
//   28      endfunction
//   29    endprogram
//   30  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AnonymousProgramErrInModuleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_in_module.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The syntax error is reported at "program;" (line 25).
TEST_F(AnonymousProgramErrInModuleTest, AnonymousProgramInModuleIsASyntaxError) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 25, 9), nullptr) << "line 25: program; inside module top";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
