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
// Arguments: TypeDefScope.hlc
// Source: tests/TypeDefScope/dut.sv
//
// CompUndeclaredPort: each port named in a non-ANSI port list shall also be declared in the module body
// as input, output, inout, ref or an interface port (Sec 23.2.2.1).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TypeDefScopeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "TypeDefScope.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TypeDefScopeTest, ReportsCompUndeclaredPort) {
  // line 1: module dut (a, b);
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("a"), 1, 13), nullptr) << "a at line 1";
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("b"), 1, 16), nullptr) << "b at line 1";
}

TEST_F(TypeDefScopeTest, ReportsUnsupportedTypespec) {
  // line 8: typedef uvmc_default_converter #(uvm_object) converter1;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvmc_default_converter"), 8, 9), nullptr)
      << "uvmc_default_converter at line 8";
  // line 7: bits_t value);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bits_t"), 7, 7), nullptr) << "bits_t at line 7";
  // line 11: uvm_object obj;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_object"), 11, 1), nullptr)
      << "uvm_object at line 11";
  // line 12: uvm_component comp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_component"), 12, 1), nullptr)
      << "uvm_component at line 12";
}

TEST_F(TypeDefScopeTest, ReportsCompUndefinedVariable) {
  // line 8: typedef uvmc_default_converter #(uvm_object) converter1;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("uvm_object"), 8, 34), nullptr)
      << "uvm_object at line 8";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
