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
// Arguments: issue_00594.hlc
// Source: tests/YosysTests/regression/issue_00594/top.v
// Source: tests/YosysTests/regression/issue_00594/testbench.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00594Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00594.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00594Test, ReportsUnsupportedTypespec) {
  // issue_00594/top.v:970: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 970, 1), nullptr)
      << "SB_IO at issue_00594/top.v:970";
  // issue_00594/top.v:977: SB_GB SB_GB(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_GB"), 977, 1), nullptr)
      << "SB_GB at issue_00594/top.v:977";
  // issue_00594/top.v:982: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 982, 1), nullptr)
      << "SB_IO at issue_00594/top.v:982";
  // issue_00594/top.v:991: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 991, 1), nullptr)
      << "SB_IO at issue_00594/top.v:991";
  // issue_00594/top.v:1000: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1000, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1000";
  // issue_00594/top.v:1009: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1009, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1009";
  // issue_00594/top.v:1018: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1018, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1018";
  // issue_00594/top.v:1027: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1027, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1027";
  // issue_00594/top.v:1036: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1036, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1036";
  // issue_00594/top.v:1045: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1045, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1045";
  // issue_00594/top.v:1054: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1054, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1054";
  // issue_00594/top.v:1063: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1063, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1063";
  // issue_00594/top.v:1072: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1072, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1072";
  // issue_00594/top.v:1081: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1081, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1081";
  // issue_00594/top.v:1090: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1090, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1090";
  // issue_00594/top.v:1099: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1099, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1099";
  // issue_00594/top.v:1108: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1108, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1108";
  // issue_00594/top.v:1117: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1117, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1117";
  // issue_00594/top.v:1126: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1126, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1126";
  // issue_00594/top.v:1135: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1135, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1135";
  // issue_00594/top.v:1144: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1144, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1144";
  // issue_00594/top.v:1153: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1153, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1153";
  // issue_00594/top.v:1162: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1162, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1162";
  // issue_00594/top.v:1171: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1171, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1171";
  // issue_00594/top.v:1180: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1180, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1180";
  // issue_00594/top.v:1189: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1189, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1189";
  // issue_00594/top.v:1198: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1198, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1198";
  // issue_00594/top.v:1207: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 1207, 1), nullptr)
      << "SB_IO at issue_00594/top.v:1207";
  // issue_00594/testbench.v:26: main uut (b,clk);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("main"), 26, 2), nullptr)
      << "main at issue_00594/testbench.v:26";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
