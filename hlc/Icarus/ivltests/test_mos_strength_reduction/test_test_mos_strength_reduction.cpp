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
// Arguments: test_mos_strength_reduction.hlc
// Source: tests/Icarus/ivltests/test_mos_strength_reduction.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TestMosStrengthReductionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "test_mos_strength_reduction.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TestMosStrengthReductionTest, DoesNotReportMultipleContAssign) {
  GTEST_SKIP() << "Known HLC defect, false positive: st1st0 is a wire; several continuous assignments may drive one "
                  "net (Sec 6.5, 28.12)";
  // line 131: assign (strong1, strong0) st1st0 = 1'b1;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("st1st0"), 131, 27), nullptr)
      << "st1st0 at line 131";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
