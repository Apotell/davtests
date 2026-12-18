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
// Arguments: t_order_multidriven.hlc
// Source: tests/Verilator/t_order_multidriven.v
//
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TOrderMultidrivenTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_order_multidriven.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TOrderMultidrivenTest, ReportsIllegalWireLhs) {
  // line 187: a_rdata <= mem[a_addr];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("a_rdata"), 187, 9), nullptr)
      << "a_rdata at line 187";
  // line 190: b_rdata <= mem[b_addr];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("b_rdata"), 190, 9), nullptr)
      << "b_rdata at line 190";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
