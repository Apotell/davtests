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

// Tests for tests/Google/chapter-23/23.2.2.1--non-ansi-undeclared-port-expression.sv
//
// SOURCE (line numbers match the .sv file)
//
//   22: module sel(b[1:0]);        // ERR: b
//   23: endmodule
//   24:
//   25: module cat({a, c});        // ERR: c
//   26:   input a;
//   27: endmodule
//   28:
//   29: module expl(.p({d, f}));   // ERR: f
//   30:   input d;
//   31: endmodule
//   32:
//   33: // N is not a port_identifier but a name used in the select (23.9): undeclared, it is an
//   34: // undefined name, while a is declared.
//   35: module idx(a[N-1:0]);      // ERR: N
//   36:   input [3:0] a;
//   37: endmodule
//
// WHAT THE LRM (IEEE 1800-2023) SAYS ABOUT IT
//
// 23.2.2.1: "Each port_identifier in a port_expression in the list of ports for the module
// declaration shall also be declared in the body of the module as one of the following port
// declarations: input, output, inout (bidirectional), ref, or as an interface port". A
// port_expression is a port_reference (an identifier with an optional select) or a concatenation of
// them (Syntax 23-2), so the rule applies to each identifier of a select, of a concatenation and of
// the expression of an explicitly named port.
//
// WHAT IS CHECKED
//
//   SelectPrefixUndeclared         CompUndeclaredPort for b (22:12)
//   ConcatenationPartUndeclared    CompUndeclaredPort for c (25:16)
//   ExplicitPortPartUndeclared     CompUndeclaredPort for f (29:20)
//   SelectIndexNameUndefined       CompUndefinedVariable for N (35:14): a name in a select is a use, not
//                                  a port_identifier, so an undeclared one is an undefined name (23.9)
//
// WHAT IS NOT CHECKED
//
//   - The diagnostic's wording. The LRM requires an error, not a particular message.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class NonAnsiUndeclaredPortExpressionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "non_ansi_undeclared_port_expression.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(NonAnsiUndeclaredPortExpressionTest, SelectPrefixUndeclared) {
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, "b", 22, 12), nullptr);
}

TEST_F(NonAnsiUndeclaredPortExpressionTest, ConcatenationPartUndeclared) {
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, "c", 25, 16), nullptr);
}

TEST_F(NonAnsiUndeclaredPortExpressionTest, ExplicitPortPartUndeclared) {
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, "f", 29, 20), nullptr);
}

TEST_F(NonAnsiUndeclaredPortExpressionTest, SelectIndexNameUndefined) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "N", 35, 14), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
