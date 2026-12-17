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
// Arguments: SimpleConstraint.hlc
// Source: tests/SimpleConstraint/top.sv
//
// CompProgramObsoleteUsage: HLC warns on every program declaration (Clause 24). This is advisory: the
// standard does not deprecate programs.
// CompMissingLifetimeKeyword: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword (Sec 6.21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SimpleConstraintTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleConstraint.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SimpleConstraintTest, ReportsCompProgramObsoleteUsage) {
  // line 4: program constaint_mode_ex;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("constaint_mode_ex"), 4, 9), nullptr)
      << "constaint_mode_ex at line 4";
}

TEST_F(SimpleConstraintTest, ReportsCompMissingLifetimeKeyword) {
  // line 51: frame_t frame = new();
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("frame"), 51, 14), nullptr)
      << "frame at line 51";
  // line 52: integer j = 0;
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("j"), 52, 14), nullptr) << "j at line 52";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
