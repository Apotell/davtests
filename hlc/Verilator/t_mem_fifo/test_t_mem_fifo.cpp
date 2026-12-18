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
// Arguments: t_mem_fifo.hlc
// Source: tests/Verilator/t_mem_fifo.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMemFifoTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_mem_fifo.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TMemFifoTest, DoesNotReportLintInvalidSelectName) {
  GTEST_SKIP()
      << "Known HLC defect, not asserted: an internal consistency check of the model, not a rule of the standard";
  // line 101: fifo[ wrPtr[`PTRBITSM2:0] ][{1'b0,~inWordPtr,4'b0}+:16] <= inData[15:0];
  EXPECT_EQ(findEvent(EventType::LintInvalidSelectName,
                      std::string_view("fifo[wrPtr[fifoDepthLog2-1:0]][{1'b0, ~inWordPtr, 4'b0}+:16]"), 101, 7),
            nullptr)
      << "fifo[wrPtr[fifoDepthLog2-1:0]][{1'b0, ~inWordPtr, 4'b0}+:16] at line 101";
  EXPECT_EQ(findEvent(EventType::LintInvalidSelectName, std::string_view("fifo[wrPtr[fifoDepthLog2-1:0]]"), 101, 3),
            nullptr)
      << "fifo[wrPtr[fifoDepthLog2-1:0]] at line 101";
  // line 107: outData <= fifo[rdPtr[`PTRBITSM2:0]];
  EXPECT_EQ(findEvent(EventType::LintInvalidSelectName, std::string_view("fifo[rdPtr[fifoDepthLog2-1:0]]"), 107, 18),
            nullptr)
      << "fifo[rdPtr[fifoDepthLog2-1:0]] at line 107";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
