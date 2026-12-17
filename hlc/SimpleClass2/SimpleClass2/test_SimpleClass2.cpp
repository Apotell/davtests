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

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: SimpleClass2.hlc
// Source: tests/SimpleClass2/top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUnusedReturnValue: calling a nonvoid function as a statement is legal but shall issue a warning
// (Sec 13.4.1).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.
//
// foo and add are declared without a return type, so they return an implicit 1-bit logic value (Sec 13.4)
// and calling them as a statement leaves that value unused (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SimpleClass2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleClass2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SimpleClass2Test, ReportsUnsupportedTypespec) {
  // line 13: extern function new (string name, uvm_component parent);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_component"), 13, 37), nullptr)
      << "uvm_component at line 13";
}

TEST_F(SimpleClass2Test, ReportsCompUnusedReturnValue) {
  // line 42: super.foo(name);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("foo"), 42, 5), nullptr) << "foo at line 42";
  // line 43: this.id_actions.add(id, action);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("add"), 43, 5), nullptr) << "add at line 43";
}

TEST_F(SimpleClass2Test, ReportsCompUndefinedVariable) {
  // line 43: this.id_actions.add(id, action);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("id"), 43, 25), nullptr) << "id at line 43";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("action"), 43, 29), nullptr)
      << "action at line 43";
  // line 44: id_actions.addq(id, action);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("id"), 44, 21), nullptr) << "id at line 44";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("action"), 44, 25), nullptr)
      << "action at line 44";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
