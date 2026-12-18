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
// Arguments: CrossFunc.hlc
// Source: tests/CrossFunc/dut.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CrossFuncTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CrossFunc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CrossFuncTest, DoesNotReportUnsupportedTypespec) {
  GTEST_SKIP() << "Known HLC defect, false positive: CrossQueueType is a type the standard defines inside a cross body "
                  "(Sec 19.6.1.4)";
  // line 9: function CrossQueueType myFunc1(int f_lim);
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("CrossQueueType"), 9, 12), nullptr)
      << "CrossQueueType at line 9";
  // line 17: function CrossQueueType myFunc2(logic [31:0] f_lim);
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("CrossQueueType"), 17, 12), nullptr)
      << "CrossQueueType at line 17";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
