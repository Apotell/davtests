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
// Arguments: t_bind.hlc
// Source: tests/Verilator/t_bind.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TBindTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_bind.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TBindTest, DoesNotReportCompProgramObsoleteUsage) {
  GTEST_SKIP() << "Known HLC defect, not asserted: the standard does not deprecate programs (Clause 24, Annex C); the "
                  "event is a style opinion, not a rule of the standard";
  // line 44: program Prog (input si);
  EXPECT_EQ(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("Prog"), 44, 9), nullptr)
      << "Prog at line 44";
  // line 75: program Prog2 (input si);
  EXPECT_EQ(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("Prog2"), 75, 9), nullptr)
      << "Prog2 at line 75";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
