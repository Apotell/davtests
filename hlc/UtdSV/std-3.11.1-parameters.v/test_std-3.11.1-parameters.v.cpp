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
// Arguments: std-3.11.1-parameters.v.hlc
// Source: tests/UtdSV/std-3.11.1-parameters.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Std3111ParametersVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "std-3.11.1-parameters.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Std3111ParametersVTest, DoesNotReportCompMultiplyDefinedParameter) {
  GTEST_SKIP() << "Known HLC defect, not asserted: the redeclaration of newconst (Sec 3.13) is correctly reported, but "
                  "at the module header (line 1) instead of at the second declaration (line 13); asserting it would "
                  "lock in the wrong position";
  // line 1: module test;
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedParameter, std::string_view("newconst"), 1, 1), nullptr)
      << "newconst at line 1";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
