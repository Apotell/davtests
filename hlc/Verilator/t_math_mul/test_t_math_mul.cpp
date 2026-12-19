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
// Arguments: t_math_mul.hlc
// Source: tests/Verilator/t_math_mul.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMathMulTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_mul.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// A signed actual connected to an unsigned port (or the reverse) is legal, the value being converted as
// in an assignment (IEEE 1800-2023 23.3.3.8); HLC warns about the signedness difference.
TEST_F(TMathMulTest, ReportsSignedUnsignedPortConn) {
  // line 19: sub sub (.in1(crc[15:0]), .in2(crc[31:16]), .out1(out1), .out2);
  EXPECT_NE(findEvent(EventType::SignedUnsignedPortConn, std::string_view("out1"), 19, 48), nullptr)
      << "out1 at line 19";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
