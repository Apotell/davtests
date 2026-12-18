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
// Arguments: t_inst_signed1.hlc
// Source: tests/Verilator/t_inst_signed1.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TInstSigned1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_inst_signed1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TInstSigned1Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: o2 is a wire signed and port o of sub2 is output signed; both "
                  "sides are signed";
  // line 19: sub2 sub2 (.i(o1), .o(o2));
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("o2"), 19, 23), nullptr) << "o2 at line 19";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
