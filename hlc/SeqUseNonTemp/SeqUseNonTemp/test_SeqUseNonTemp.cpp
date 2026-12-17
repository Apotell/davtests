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
// Arguments: SeqUseNonTemp.hlc
// Source: tests/SeqUseNonTemp/dut.sv
//
// CompMultiplyDefinedProperty: the same property name is declared twice in one module; within a name
// space it shall be illegal to redeclare a name (Sec 3.13).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SeqUseNonTempTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SeqUseNonTemp.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SeqUseNonTempTest, ReportsCompMultiplyDefinedProperty) {
  // line 15: property p1_count_increment;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedProperty, std::string_view("p1_count_increment"), 15, 1), nullptr)
      << "p1_count_increment at line 15";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
