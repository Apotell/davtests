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
// Arguments: issue_00940.hlc
// Source: tests/YosysTests/regression/issue_00940/TopEntity.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00940Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00940.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign c$app_arg_8 = $unsigned(r);";
  // line 6472: assign c$app_arg_8 = $unsigned(r);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("r"), 6472, 34), nullptr) << "r at line 6472";
}

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign c$bv_3 = ($unsigned(result_84));";
  // line 6478: assign c$bv_3 = ($unsigned(result_84));
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("result_84"), 6478, 30), nullptr)
      << "result_84 at line 6478";
}

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn3) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign c$app_arg_9 = $unsigned(r_0);";
  // line 6500: assign c$app_arg_9 = $unsigned(r_0);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("r_0"), 6500, 34), nullptr)
      << "r_0 at line 6500";
}

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn4) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign c$bv_4 = ($unsigned(result_85));";
  // line 6506: assign c$bv_4 = ($unsigned(result_85));
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("result_85"), 6506, 30), nullptr)
      << "result_85 at line 6506";
}

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn5) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign ds3 = ($unsigned(c$ds3_app_arg));";
  // line 6550: assign ds3 = ($unsigned(c$ds3_app_arg));
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("c$ds3_app_arg"), 6550, 27), nullptr)
      << "c$ds3_app_arg at line 6550";
}

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn6) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: not a port connection: assign ds3_0 = ($unsigned(c$ds3_app_arg_0));";
  // line 6580: assign ds3_0 = ($unsigned(c$ds3_app_arg_0));
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("c$ds3_app_arg_0"), 6580, 29), nullptr)
      << "c$ds3_app_arg_0 at line 6580";
}

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn7) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign c$bv_9 = "
                  "(($unsigned(c_internalRotation)) >> (64'sd20));";
  // line 8749: assign c$bv_9 = (($unsigned(c_internalRotation)) >> (64'sd20));
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("c_internalRotation"), 8749, 31), nullptr)
      << "c_internalRotation at line 8749";
}

TEST_F(Issue00940Test, DoesNotReportSignedUnsignedPortConn8) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: assign wild_6 = $signed(n);";
  // line 17963: assign wild_6 = $signed(n);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("n"), 17963, 27), nullptr)
      << "n at line 17963";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
