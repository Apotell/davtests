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

// Tests for 8--class-syntax-illegal.sv, 8--interface-class-nested-illegal.sv,
// 8--interface-class-constraint-illegal.sv and 8--interface-class-covergroup-illegal.sv: Clause 8 forms
// the class syntax does not allow (8.12, 8.15, 8.26, 8.26.9).
//
// Checked: a syntax error is reported at the offending token (line:column in the fixtures). An error
// after which the parser does not recover (a class item an interface class cannot hold) is alone in its
// file or last in it.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class ClassSyntaxIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8--class-syntax-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassSyntaxIllegalTest, TypedConstructorCallForAShallowCopy) {
  // 8.12: "It shall be illegal to use a typed constructor call for a shallow copy (see 8.8)." The syntax
  // (8.8, A.2.4) is class_new ::= [ class_scope ] new [ ( list_of_arguments ) ] | new expression.
  EXPECT_NE(findEvent(EventType::ParseError, 26, 21), nullptr) << "c2 = sc_cls::new c1";
}

TEST_F(ClassSyntaxIllegalTest, SuperSuper) {
  // 8.15: "There is no way to reach higher (for example, super.super.count is not allowed)." The syntax
  // (A.8.4) is implicit_class_handle ::= this | super | this . super.
  EXPECT_NE(findEvent(EventType::ParseError, 42, 14), nullptr);
}

TEST_F(ClassSyntaxIllegalTest, SuperNewAfterAStatement) {
  // 8.15: "A super.new call shall be the first statement executed in the constructor." The syntax of a
  // class constructor (8.3) places super.new before the function statements.
  EXPECT_NE(findEvent(EventType::ParseError, 50, 10), nullptr);
}

TEST_F(ClassSyntaxIllegalTest, ClassNestedInAnInterfaceClass) {
  // 8.26: "Constraint blocks, covergroups, and nested classes (see 8.23) shall not be allowed in an
  // interface class."
  EXPECT_NE(findEvent(EventType::ParseError, 55, 2), nullptr);
}

TEST_F(ClassSyntaxIllegalTest, InterfaceClassNestedInAnInterfaceClass) {
  // 8.26: "An interface class shall not be nested within another interface class."
  EXPECT_NE(findEvent(EventType::ParseError, 23, 2), nullptr);
}

TEST_F(ClassSyntaxIllegalTest, ConstraintOrCovergroupInAnInterfaceClass) {
  // 8.26.9: "Constraint blocks and covergroups shall not be declared in interface classes."
  EXPECT_NE(findEvent(EventType::ParseError, 24, 2), nullptr) << "constraint c";
  EXPECT_NE(findEvent(EventType::ParseError, 25, 2), nullptr) << "covergroup cg";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
