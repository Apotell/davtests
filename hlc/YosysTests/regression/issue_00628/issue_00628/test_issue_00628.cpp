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
// Arguments: issue_00628.hlc
// Source: tests/YosysTests/regression/issue_00628/top.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Issue00628Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "issue_00628.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Issue00628Test, ReportsUnsupportedTypespec) {
  // line 12: SB_LUT4 #(.LUT_INIT({1'b0, KEEP, KEEP, 1'b0})) magic_zro_zro (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(zro_zro));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 12, 2), nullptr)
      << "SB_LUT4 at line 12";
  // line 13: SB_LUT4 #(.LUT_INIT({1'b0, KEEP, FLIP, 1'b0})) magic_zro_not (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(zro_not));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 13, 2), nullptr)
      << "SB_LUT4 at line 13";
  // line 14: SB_LUT4 #(.LUT_INIT({1'b0, FLIP, KEEP, 1'b0})) magic_zro_buf (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(zro_buf));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 14, 2), nullptr)
      << "SB_LUT4 at line 14";
  // line 15: SB_LUT4 #(.LUT_INIT({1'b0, FLIP, FLIP, 1'b0})) magic_zro_one (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(zro_one));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 15, 2), nullptr)
      << "SB_LUT4 at line 15";
  // line 17: SB_LUT4 #(.LUT_INIT({1'b0, KEEP, FLIP, 1'b1})) magic_not_zro (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(not_zro));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 17, 2), nullptr)
      << "SB_LUT4 at line 17";
  // line 18: SB_LUT4 #(.LUT_INIT({1'b0, KEEP, KEEP, 1'b1})) magic_not_not (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(not_not));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 18, 2), nullptr)
      << "SB_LUT4 at line 18";
  // line 19: SB_LUT4 #(.LUT_INIT({1'b0, FLIP, FLIP, 1'b1})) magic_not_buf (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(not_buf));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 19, 2), nullptr)
      << "SB_LUT4 at line 19";
  // line 20: SB_LUT4 #(.LUT_INIT({1'b0, FLIP, KEEP, 1'b1})) magic_not_one (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(not_one));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 20, 2), nullptr)
      << "SB_LUT4 at line 20";
  // line 22: SB_LUT4 #(.LUT_INIT({1'b1, FLIP, KEEP, 1'b0})) magic_buf_zro (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(buf_zro));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 22, 2), nullptr)
      << "SB_LUT4 at line 22";
  // line 23: SB_LUT4 #(.LUT_INIT({1'b1, FLIP, FLIP, 1'b0})) magic_buf_not (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(buf_not));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 23, 2), nullptr)
      << "SB_LUT4 at line 23";
  // line 24: SB_LUT4 #(.LUT_INIT({1'b1, KEEP, KEEP, 1'b0})) magic_buf_buf (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(buf_buf));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 24, 2), nullptr)
      << "SB_LUT4 at line 24";
  // line 25: SB_LUT4 #(.LUT_INIT({1'b1, KEEP, FLIP, 1'b0})) magic_buf_one (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(buf_one));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 25, 2), nullptr)
      << "SB_LUT4 at line 25";
  // line 27: SB_LUT4 #(.LUT_INIT({1'b1, FLIP, FLIP, 1'b1})) magic_one_zro (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(one_zro));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 27, 2), nullptr)
      << "SB_LUT4 at line 27";
  // line 28: SB_LUT4 #(.LUT_INIT({1'b1, FLIP, KEEP, 1'b1})) magic_one_not (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(one_not));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 28, 2), nullptr)
      << "SB_LUT4 at line 28";
  // line 29: SB_LUT4 #(.LUT_INIT({1'b1, KEEP, FLIP, 1'b1})) magic_one_buf (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(one_buf));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 29, 2), nullptr)
      << "SB_LUT4 at line 29";
  // line 30: SB_LUT4 #(.LUT_INIT({1'b1, KEEP, KEEP, 1'b1})) magic_one_one (.I0(a), .I1(a), .I2(a), .I3(a),
  // .O(one_one));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 30, 2), nullptr)
      << "SB_LUT4 at line 30";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
