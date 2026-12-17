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
// Arguments: SimpleTask.hlc
// Source: tests/SimpleTask/top_2.v
//
// CompMultiplyDefinedDesignUnit: module names share the definitions name space (Sec 3.13), so a second
// module with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SimpleTaskTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleTask.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SimpleTaskTest, ReportsCompMultiplyDefinedDesignUnit) {
  // line 2: module bus_wr_rd_task();
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("bus_wr_rd_task"), 2, 1), nullptr)
      << "bus_wr_rd_task at line 2";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
