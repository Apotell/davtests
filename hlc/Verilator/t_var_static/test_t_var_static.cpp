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
// Arguments: t_var_static.hlc
// Source: tests/Verilator/t_var_static.v
//
// CompMissingLifetimeKeyword: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword (Sec 6.21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVarStaticTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_var_static.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVarStaticTest, ReportsCompMissingLifetimeKeyword) {
  // line 14: int st = 2; st++; return st;
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("st"), 14, 11), nullptr)
      << "st at line 14";
  // line 24: int st = 2; st++; return st;
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("st"), 24, 11), nullptr)
      << "st at line 24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
