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
// Arguments: OSERDESE2.hlc
// Source: tests/XilinxUnisimLibrary/verilog/src/unisims/OSERDESE2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class OSERDESE2Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "OSERDESE2.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(OSERDESE2Test, ReportsUnsupportedTypespec) {
  // line 380: B_OSERDESE2 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B_OSERDESE2"), 380, 3), nullptr)
      << "B_OSERDESE2 at line 380";
}

TEST_F(OSERDESE2Test, DoesNotReportMultipleContAssign) {
  GTEST_SKIP() << "Known HLC defect, false positive: SHIFTIN1_in is a net; a net may be driven by more than one "
                  "continuous assignment (Sec 6.5, 10.3); only a variable is limited to one";
  // line 288: assign SHIFTIN1_in = delay_SHIFTIN1;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("SHIFTIN1_in"), 288, 10), nullptr)
      << "SHIFTIN1_in at line 288";
}

TEST_F(OSERDESE2Test, DoesNotReportMultipleContAssign2) {
  GTEST_SKIP() << "Known HLC defect, false positive: SHIFTIN2_in is a net; a net may be driven by more than one "
                  "continuous assignment (Sec 6.5, 10.3); only a variable is limited to one";
  // line 289: assign SHIFTIN2_in = delay_SHIFTIN2;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("SHIFTIN2_in"), 289, 10), nullptr)
      << "SHIFTIN2_in at line 289";
}

TEST_F(OSERDESE2Test, DoesNotReportMultipleContAssign3) {
  GTEST_SKIP() << "Known HLC defect, false positive: TBYTEIN_in is a net; a net may be driven by more than one "
                  "continuous assignment (Sec 6.5, 10.3); only a variable is limited to one";
  // line 294: assign TBYTEIN_in = delay_TBYTEIN;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("TBYTEIN_in"), 294, 10), nullptr)
      << "TBYTEIN_in at line 294";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
