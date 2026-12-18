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
// Arguments: zinit_error.hlc
// Source: tests/YosysTests/simple/zinit_error/top.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// CompAssignmentTruncation: the right-hand side has more significant bits than the target; the most
// significant bits are truncated (Sec 10.7).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ZinitErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "zinit_error.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ZinitErrorTest, ReportsCompMultiplyDefinedDesignUnit) {
  // line 1: module adff
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("adff"), 1, 1), nullptr)
      << "adff at line 1";
  // line 17: module adffn
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("adffn"), 17, 1), nullptr)
      << "adffn at line 17";
  // line 34: module dffe
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("dffe"), 34, 1), nullptr)
      << "dffe at line 34";
  // line 48: module dffsr
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("dffsr"), 48, 1), nullptr)
      << "dffsr at line 48";
  // line 66: module ndffnsnr
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("ndffnsnr"), 66, 1), nullptr)
      << "ndffnsnr at line 66";
  // line 84: module top (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 84, 1), nullptr)
      << "top at line 84";
}

TEST_F(ZinitErrorTest, ReportsCompAssignmentTruncation) {
  // line 21: q = 3'b111;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("q"), 21, 11), nullptr) << "q at line 21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
