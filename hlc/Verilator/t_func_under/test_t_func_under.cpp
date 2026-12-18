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
// Arguments: t_func_under.hlc
// Source: tests/Verilator/t_func_under.v
//
// CompMissingLifetimeKeyword: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword (Sec 6.21).
// CompMultiplyDefinedVariable: within a name space it shall be illegal to redeclare a name (Sec 3.13);
// inside a function, it shall be illegal to declare an object with the name of the function (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TFuncUnderTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_func_under.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TFuncUnderTest, ReportsCompMissingLifetimeKeyword) {
  // line 15: integer log2 = (x < 2) ? 1 : (x < 4) ? 2 : (x < 8) ? 3 : 4;
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("log2"), 15, 15), nullptr)
      << "log2 at line 15";
}

TEST_F(TFuncUnderTest, ReportsCompMultiplyDefinedVariable) {
  // line 14: function log2 (input [3:0] x);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("log2"), 14, 13), nullptr)
      << "log2 at line 14";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
