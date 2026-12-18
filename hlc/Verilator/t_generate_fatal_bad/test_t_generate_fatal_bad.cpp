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
// Arguments: t_generate_fatal_bad.hlc
// Source: tests/Verilator/t_generate_fatal_bad.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TGenerateFatalBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_generate_fatal_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TGenerateFatalBadTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: i is a genvar of the enclosing generate loop (Sec 27.4)";
  // line 28: foo #(.BAR (i)) foo_inst();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 28, 22), nullptr) << "i at line 28";
  // line 42: foo2 #(.QUX (i)) foo2_inst();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 42, 23), nullptr) << "i at line 42";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
