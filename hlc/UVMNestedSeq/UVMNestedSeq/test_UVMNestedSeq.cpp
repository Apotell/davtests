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
// Arguments: UVMNestedSeq.hlc
// Source: tests/UVMNestedSeq/testbench2.sv
// Source: tests/UVMNestedSeq/testbench3.sv
// Source: tests/UVMNestedSeq/testbench4.sv
//
// CompMultiplyDefinedPackage: package names are global across compilation units (Sec 3.13), so a second
// package with the same name collides with the first.
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UVMNestedSeqTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UVMNestedSeq.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UVMNestedSeqTest, ReportsCompMultiplyDefinedPackage) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedPackage, std::string_view("my_pkg")), nullptr)
      << "my_pkg, reported without a position";
}

TEST_F(UVMNestedSeqTest, ReportsCompMultiplyDefinedDesignUnit) {
  // testbench2.sv:293: module top;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 293, 1), nullptr)
      << "top at testbench2.sv:293";
  // testbench3.sv:293: module top;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 293, 1), nullptr)
      << "top at testbench3.sv:293";
  // testbench4.sv:293: module top;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 293, 1), nullptr)
      << "top at testbench4.sv:293";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("my_pkg")), nullptr)
      << "my_pkg, reported without a position";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
