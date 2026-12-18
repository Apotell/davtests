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
// Arguments: wreduce_memx.hlc
// Source: tests/YosysTests/simple/wreduce_memx/top_.v
// Source: tests/YosysTests/simple/wreduce_memx/testbench.v
// Source: tests/YosysTests/simple/wreduce_memx/testbench_.v
//
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class WreduceMemxTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "wreduce_memx.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WreduceMemxTest, ReportsCompMultiplyDefinedDesignUnit) {
  // wreduce_memx/top_.v:1: module top ( in_data, do );
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 1, 1), nullptr)
      << "top at wreduce_memx/top_.v:1";
  // wreduce_memx/testbench.v:1: module testbench;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("testbench"), 1, 1), nullptr)
      << "testbench at wreduce_memx/testbench.v:1";
}

TEST_F(WreduceMemxTest, ReportsCompUnknownPortPending) {
  GTEST_SKIP() << "top is defined more than once among the given files; whether this port exists only follows from "
                  "which of the definitions is kept, which the standard does not say";
  // wreduce_memx/testbench_.v:26: .in_data (a ),
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("in_data"), 26, 10), nullptr)
      << "in_data at wreduce_memx/testbench_.v:26";
  // wreduce_memx/testbench_.v:27: .do (y )
  EXPECT_NE(findEvent(EventType::CompUnknownPort, std::string_view("do"), 27, 10), nullptr)
      << "do at wreduce_memx/testbench_.v:27";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
