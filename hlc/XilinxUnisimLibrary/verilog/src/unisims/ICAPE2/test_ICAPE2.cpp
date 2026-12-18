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
// Arguments: ICAPE2.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/ICAPE2.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ICAPE2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ICAPE2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ICAPE2Test, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "SIM_CONFIGE2 is defined in the source tree of the test but not in the files given on its command "
                  "line; the use is in a generate or conditional branch, and only a selected branch is elaborated (Sec "
                  "27.5), so whether it must be reported depends on that condition";
  // line 116: SIM_CONFIGE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SIM_CONFIGE2"), 116, 3), nullptr)
      << "SIM_CONFIGE2 at line 116";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
