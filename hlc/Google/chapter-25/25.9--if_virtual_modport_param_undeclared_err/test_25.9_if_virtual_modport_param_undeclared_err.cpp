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

// Tests for tests/Google/chapter-25/25.9--if_virtual_modport_param_undeclared_err.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC log.
//   - 25.9: a virtual interface type can carry parameter values and select a modport.
//   - 23.9: a name is looked up in the scope where it is used and the scopes enclosing it; an interface
//     type is not a scope, so a name in its parameter values is looked up from the declaration's scope.
//
// Checked:
//   - ERR: in "virtual w_if #(P).mp v" (line 31), P is not declared in top (w_if's own parameter P is not
//     visible there), so it is an undefined name
//
// Source under test (line numbers match the .sv file):
//  25  interface w_if #(parameter int N = 8, parameter int P = 2);
//  26    logic [N-1:0] data;
//  27    modport mp(input data);
//  28  endinterface
//  29
//  30  module top;
//  31    virtual w_if #(P).mp v;   // ERR: P is not declared in top
//  32  endmodule

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class IfVirtualModportParamUndeclaredErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9--if_virtual_modport_param_undeclared_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfVirtualModportParamUndeclaredErrTest, UndeclaredNameInParameterValue) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "P", 31, 18), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
