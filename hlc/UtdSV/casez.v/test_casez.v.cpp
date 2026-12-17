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
// Arguments: casez.v.hlc
// Source: tests/UtdSV/casez.v
//
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CasezVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "casez.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CasezVTest, ReportsIllegalWireLhs) {
  // line 11: shifter = 32'b1;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("shifter"), 11, 5), nullptr) << "shifter at line 11";
  // line 13: result = shifter << 4;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("result"), 13, 5), nullptr) << "result at line 13";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
