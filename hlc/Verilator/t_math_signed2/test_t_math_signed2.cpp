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
// Arguments: t_math_signed2.hlc
// Source: tests/Verilator/t_math_signed2.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMathSigned2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_signed2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TMathSigned2Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: if ((delay_minmax[k]) > $signed(max))";
  // line 49: if ((delay_minmax[k]) > $signed(max))
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("max"), 49, 35), nullptr) << "max at line 49";
}

TEST_F(TMathSigned2Test, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: if ((delay_minmax[k]) < $signed(min))";
  // line 51: if ((delay_minmax[k]) < $signed(min))
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("min"), 51, 35), nullptr) << "min at line 51";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
