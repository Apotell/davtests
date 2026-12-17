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
// Arguments: ClassTypeParamAlias.hlc
// Source: tests/ClassTypeParamAlias/dut.sv
//
// CompLocalparamNoValue: a parameter declared in a class body is a local parameter (Sec 6.20.1) and
// shall have a value (Sec 6.20.4).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassTypeParamAliasTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassTypeParamAlias.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassTypeParamAliasTest, ReportsCompLocalparamNoValue) {
  // line 4: parameter type AT;
  EXPECT_NE(findEvent(EventType::CompLocalparamNoValue, std::string_view("AT"), 4, 18), nullptr) << "AT at line 4";
  // line 8: localparam type GT = mypkg::GlueType, GT2;
  EXPECT_NE(findEvent(EventType::CompLocalparamNoValue, std::string_view("GT2"), 8, 41), nullptr) << "GT2 at line 8";
  // line 9: localparam type HT1, HT2 = mypkg::ModuleType#(N+M);
  EXPECT_NE(findEvent(EventType::CompLocalparamNoValue, std::string_view("HT1"), 9, 19), nullptr) << "HT1 at line 9";
}

TEST_F(ClassTypeParamAliasTest, ReportsUnsupportedTypespec) {
  // line 7: parameter type CT1 = Ctype1, CT2 = Ctype2;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Ctype1"), 7, 24), nullptr)
      << "Ctype1 at line 7";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("Ctype2"), 7, 38), nullptr)
      << "Ctype2 at line 7";
  // line 8: localparam type GT = mypkg::GlueType, GT2;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mypkg::GlueType"), 8, 24), nullptr)
      << "mypkg::GlueType at line 8";
  // line 9: localparam type HT1, HT2 = mypkg::ModuleType#(N+M);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mypkg::ModuleType"), 9, 30), nullptr)
      << "mypkg::ModuleType at line 9";
}

TEST_F(ClassTypeParamAliasTest, ReportsCompUndefinedVariable) {
  // line 9: localparam type HT1, HT2 = mypkg::ModuleType#(N+M);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 9, 49), nullptr) << "N at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("M"), 9, 51), nullptr) << "M at line 9";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
