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
// Arguments: t_var_const_bad.hlc
// Source: tests/Verilator/t_var_const_bad.v
//
// CompAssignmentToConst: a const variable shall not be written after its declaration (Sec 6.20.6).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TVarConstBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_var_const_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TVarConstBadTest, ReportsCompAssignmentToConst) {
  // line 16: five = 3'd4;
  EXPECT_NE(findEvent(EventType::CompAssignmentToConst, std::string_view("five"), 16, 7), nullptr) << "five at line 16";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
