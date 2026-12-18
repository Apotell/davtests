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
// Arguments: t_case_default_bad.hlc
// Source: tests/Verilator/t_case_default_bad.v
//
// CompDuplicateDeclaration: a case statement shall have at most one default item (Sec 12.5).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TCaseDefaultBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_case_default_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TCaseDefaultBadTest, ReportsCompDuplicateDeclaration) {
  // line 15: default: $stop;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("t"), 15, 9), nullptr) << "t at line 15";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
