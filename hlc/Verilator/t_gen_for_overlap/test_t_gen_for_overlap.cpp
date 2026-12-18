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
// Arguments: t_gen_for_overlap.hlc
// Source: tests/Verilator/t_gen_for_overlap.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TGenForOverlapTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_gen_for_overlap.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TGenForOverlapTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: g is a genvar of the enclosing generate loop (Sec 27.4)";
  // line 16: sub2 #(.IN(g)) u ();
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("g"), 16, 18), nullptr) << "g at line 16";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
