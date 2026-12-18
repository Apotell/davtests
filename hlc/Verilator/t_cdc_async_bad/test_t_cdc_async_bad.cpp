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
// Arguments: t_cdc_async_bad.hlc
// Source: tests/Verilator/t_cdc_async_bad.v
//
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TCdcAsyncBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_cdc_async_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TCdcAsyncBadTest, ReportsCompUndefinedSystemFunction) {
  // line 52: wire rst6a_bad_n = rst6_bad_n ^ $c1("0"); // $c prevents optimization
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c1"), 52, 36), nullptr)
      << "c1 at line 52";
  // line 53: wire rst6b_bad_n = rst6_bad_n ^ $c1("1");
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c1"), 53, 36), nullptr)
      << "c1 at line 53";
}

TEST_F(TCdcAsyncBadTest, ReportsIllegalWireLhs) {
  // line 73: if (!rst_n) q <= 1'b0;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q"), 73, 19), nullptr) << "q at line 73";
  // line 74: else q <= d;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("q"), 74, 12), nullptr) << "q at line 74";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
