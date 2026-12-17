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
// Arguments: class_member_test_47.hlc
// Source: tests/Google/generic/member/class_member_test_47.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// CompMultiplyDefinedTypedef: the same type name is declared twice in one class; within a name space
// it shall be illegal to redeclare a name (Sec 3.13).
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest47Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_47.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMemberTest47Test, ReportsUnsupportedTypespec) {
  // line 7: typedef struct { int i; bool b; } mystruct;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bool"), 7, 25), nullptr) << "bool at line 7";
}

TEST_F(ClassMemberTest47Test, ReportsCompUndefinedInterface) {
  // line 9: typedef virtual blah_if harness_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 9, 17), nullptr)
      << "blah_if at line 9";
  // line 10: typedef virtual interface blah_if harness_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 10, 27), nullptr)
      << "blah_if at line 10";
  // line 11: typedef virtual blah_if#(N) foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 11, 17), nullptr)
      << "blah_if at line 11";
  // line 12: typedef virtual blah_if#(N).modport_id foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 12, 17), nullptr)
      << "blah_if at line 12";
}

TEST_F(ClassMemberTest47Test, ReportsCompMultiplyDefinedTypedef) {
  // line 10: typedef virtual interface blah_if harness_if;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTypedef, std::string_view("harness_if"), 10, 1), nullptr)
      << "harness_if at line 10";
  // line 12: typedef virtual blah_if#(N).modport_id foo_if;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTypedef, std::string_view("foo_if"), 12, 1), nullptr)
      << "foo_if at line 12";
}

TEST_F(ClassMemberTest47Test, ReportsCompUndefinedVariable) {
  // line 11: typedef virtual blah_if#(N) foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 11, 26), nullptr) << "N at line 11";
  // line 12: typedef virtual blah_if#(N).modport_id foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 12, 26), nullptr) << "N at line 12";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
