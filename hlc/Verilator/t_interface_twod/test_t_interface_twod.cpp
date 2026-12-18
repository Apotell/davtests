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
// Arguments: t_interface_twod.hlc
// Source: tests/Verilator/t_interface_twod.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TInterfaceTwodTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_interface_twod.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TInterfaceTwodTest, ReportsUnsupportedTypespecPending) {
  GTEST_SKIP() << "ifc is defined in the source tree of the test but not in the files given on its command line; the "
                  "use is in a generate or conditional branch, and only a selected branch is elaborated (Sec 27.5), so "
                  "whether it must be reported depends on that condition";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ifc::i")), nullptr)
      << "ifc::i, reported without a position";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ifc::i")), nullptr)
      << "ifc::i, reported without a position";
}

TEST_F(TInterfaceTwodTest, DoesNotReportCompIllegalVariableOnInoutPort) {
  GTEST_SKIP() << "Known HLC defect, false positive: in the port list \"ifc.i isuba, isubb\" the second port inherits "
                  "the interface port type of the first (Sec 23.2.2.3); HLC treats isubb as an inout variable and "
                  "cannot resolve ifc.i";
  // line 40: ifc.i isuba, isubb,
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("isubb"), 40, 17), nullptr)
      << "isubb at line 40";
}

TEST_F(TInterfaceTwodTest, DoesNotReportUnsupportedTypespec) {
  GTEST_SKIP() << "Known HLC defect, false positive: in the port list \"ifc.i isuba, isubb\" the second port inherits "
                  "the interface port type of the first (Sec 23.2.2.3); HLC treats isubb as an inout variable and "
                  "cannot resolve ifc.i";
  // line 40: ifc.i isuba, isubb,
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("ifc::i"), 40, 17), nullptr)
      << "ifc::i at line 40";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
