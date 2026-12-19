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

// IEEE 1800-2023 Sec 28.12: "Nets with user-defined nettypes shall not have strength levels."
// Syntax 6-1: nettype_declaration ::= nettype data_type nettype_identifier [ with [ package_scope |
// class_scope ] tf_identifier ] ; | nettype [ package_scope | class_scope ] nettype_identifier
// nettype_identifier ; so a strength cannot follow the keyword nettype, and the declaration is a
// syntax error.
// Source: tests/Google/chapter-28/28.12--nettype_decl_strength_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class NettypeDeclStrengthErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.12--nettype_decl_strength_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(NettypeDeclStrengthErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 24, 8), nullptr) << "at '('";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
