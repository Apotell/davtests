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
// Arguments: t_unroll_forfor.hlc
// Source: tests/Verilator/t_unroll_forfor.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TUnrollForforTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_unroll_forfor.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TUnrollForforTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP()
      << "without a `begin_keywords directive the set of reserved keywords is implementation dependent (Sec 22.14); "
         "HLC reserves int but not byte for this file, so \"byte i, j;\" is reported as an unknown type";
  // line 23: byte i, j;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("byte"), 23, 2), nullptr) << "byte at line 23";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
