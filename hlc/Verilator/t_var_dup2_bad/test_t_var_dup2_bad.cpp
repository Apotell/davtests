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
// Arguments: t_var_dup2_bad.hlc
// Source: tests/Verilator/t_var_dup2_bad.v
//
// CompIllegalPortRedeclaration: an ANSI port declaration describes the port completely; the port identifier
// shall not be redeclared, in part or in full, inside the module body (Sec 23.2.2.2).
// CompDuplicateDeclaration: within a name space it shall be illegal to declare a name twice (Sec 3.13).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVarDup2BadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_var_dup2_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVarDup2BadTest, ReportsCompIllegalPortRedeclaration) {
  // line 12: wire bad_o_w;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("bad_o_w"), 12, 9), nullptr)
      << "bad_o_w at line 12";
  // line 13: reg bad_o_r;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("bad_o_r"), 13, 9), nullptr)
      << "bad_o_r at line 13";
}

TEST_F(TVarDup2BadTest, ReportsCompDuplicateDeclaration) {
  // line 12: wire bad_o_w;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("bad_o_w"), 12, 9), nullptr)
      << "bad_o_w at line 12";
  // line 13: reg bad_o_r;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("bad_o_r"), 13, 9), nullptr)
      << "bad_o_r at line 13";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
