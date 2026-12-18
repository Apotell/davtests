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
// Arguments: write_smt2_error.hlc
// Source: tests/YosysTests/backends/write_smt2_error/top1.v
// Source: tests/YosysTests/backends/write_smt2_error/top2.v
// Source: tests/YosysTests/backends/write_smt2_error/top3.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class WriteSmt2ErrorTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "write_smt2_error.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WriteSmt2ErrorTest, ReportsCompMultiplyDefinedDesignUnit) {
  // write_smt2_error/top1.v:1: module tristate (en, i, o);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("tristate"), 1, 1), nullptr)
      << "tristate at write_smt2_error/top1.v:1";
  // write_smt2_error/top1.v:24: module top (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 24, 1), nullptr)
      << "top at write_smt2_error/top1.v:24";
  // write_smt2_error/top2.v:1: module tristate (en, i, o);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("tristate"), 1, 1), nullptr)
      << "tristate at write_smt2_error/top2.v:1";
  // write_smt2_error/top2.v:26: module top (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 26, 1), nullptr)
      << "top at write_smt2_error/top2.v:26";
  // write_smt2_error/top3.v:1: module tristate (en, i, o);
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("tristate"), 1, 1), nullptr)
      << "tristate at write_smt2_error/top3.v:1";
  // write_smt2_error/top3.v:26: module top (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 26, 1), nullptr)
      << "top at write_smt2_error/top3.v:26";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
