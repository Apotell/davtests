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
// Arguments: t_mem_slice_conc_bad.hlc
// Source: tests/Verilator/t_mem_slice_conc_bad.v
//
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMemSliceConcBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_mem_slice_conc_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TMemSliceConcBadTest, ReportsIllegalWireLhs) {
  // line 45: rst <= 1'b0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("rst"), 45, 3), nullptr) << "rst at line 45";
  // line 49: rst <= 1'b1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("rst"), 49, 3), nullptr) << "rst at line 49";
  // line 52: rst <= 1'b0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("rst"), 52, 3), nullptr) << "rst at line 52";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
