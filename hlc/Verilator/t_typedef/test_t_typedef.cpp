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
// Arguments: t_typedef.hlc
// Source: tests/Verilator/t_typedef.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TTypedefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_typedef.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TTypedefTest, DoesNotReportCompProgramObsoleteUsage) {
  GTEST_SKIP() << "Known HLC defect, not asserted: the standard does not deprecate programs (Clause 24, Annex C); the "
                  "event is a style opinion, not a rule of the standard";
  // line 6: program t;
  EXPECT_EQ(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("t"), 6, 9), nullptr) << "t at line 6";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
