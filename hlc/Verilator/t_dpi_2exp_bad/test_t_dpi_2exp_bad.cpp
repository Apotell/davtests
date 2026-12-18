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
// Arguments: t_dpi_2exp_bad.hlc
// Source: tests/Verilator/t_dpi_2exp_bad.v
//
// CompMultiplyDefinedTaskFunc: only one export declaration is permitted per subroutine in a scope
// (Sec 35.7, which applies to exported tasks by Sec 35.8).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TDpi2expBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_dpi_2exp_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TDpi2expBadTest, ReportsCompMultiplyDefinedTaskFunc) {
  // line 11: export "DPI-C" dpix_t_int_renamed = task dpix_twice;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTaskFunc, std::string_view("dpix_twice"), 11, 4), nullptr)
      << "dpix_twice at line 11";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
