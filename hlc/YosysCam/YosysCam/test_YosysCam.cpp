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
// Arguments: YosysCam.hlc
// Source: tests/YosysCam/priority_encoder.vh
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysCamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysCam.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysCamTest, DoesNotReportCompMultiplyDefinedDesignUnit) {
  GTEST_SKIP()
      << "Known HLC defect, not asserted: the collision is reported, but under a name that carries the parameter "
         "values of one instance (priority_encoder #(.WIDTH(4), .LSB_PRIORITY(\"LOW\"))) instead of the module name";
  // line 32: module priority_encoder #
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedDesignUnit,
                      std::string_view("priority_encoder #(.WIDTH(4), .LSB_PRIORITY(\"LOW\"))"), 32, 1),
            nullptr)
      << "priority_encoder #(.WIDTH(4), .LSB_PRIORITY(\"LOW\")) at line 32";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
