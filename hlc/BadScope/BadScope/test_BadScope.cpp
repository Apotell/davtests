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
// Arguments: BadScope.hlc
// Source: tests/BadScope/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BadScopeTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BadScope.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BadScopeTest, ReportsUnsupportedTypespec) {
  // line 17: priv_lvl_e mpp;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("priv_lvl_e"), 17, 5), nullptr)
      << "priv_lvl_e at line 17";
}

TEST_F(BadScopeTest, ReportsCompUndefinedVariable) {
  // line 23: mpp: PRIV_LVL_U,
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PRIV_LVL_U"), 23, 49), nullptr)
      << "PRIV_LVL_U at line 23";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
