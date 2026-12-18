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
// Arguments: ISERDESE2.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/ISERDESE2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ISERDESE2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ISERDESE2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ISERDESE2Test, ReportsUnsupportedTypespec) {
  // line 586: B_ISERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B_ISERDESE2"), 586, 3), nullptr)
      << "B_ISERDESE2 at line 586";
}

TEST_F(ISERDESE2Test, DoesNotReportMultipleContAssign) {
  GTEST_SKIP() << "Known HLC defect, false positive: delay_DYNCLKDIVSEL is a net; a net may be driven by more than one "
                  "continuous assignment (Sec 6.5, 10.3); only a variable is limited to one";
  // line 286: assign #(in_delay) delay_DYNCLKDIVSEL = DYNCLKDIVSEL;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("delay_DYNCLKDIVSEL"), 286, 22), nullptr)
      << "delay_DYNCLKDIVSEL at line 286";
}

TEST_F(ISERDESE2Test, DoesNotReportMultipleContAssign2) {
  GTEST_SKIP() << "Known HLC defect, false positive: delay_DYNCLKSEL is a net; a net may be driven by more than one "
                  "continuous assignment (Sec 6.5, 10.3); only a variable is limited to one";
  // line 287: assign #(in_delay) delay_DYNCLKSEL = DYNCLKSEL;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("delay_DYNCLKSEL"), 287, 22), nullptr)
      << "delay_DYNCLKSEL at line 287";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
