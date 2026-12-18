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
// Arguments: t_pp_misdef_bad.hlc
// Source: tests/Verilator/t_pp_misdef_bad.v
//
// PpUnkownMacro: a text macro shall be defined before it is used (Sec 22.5.1); `verilog, `remove_gatenames,
// `remove_netnames and the misspelled names are not defined macros, nor directives of Clause 22.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TPpMisdefBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_pp_misdef_bad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TPpMisdefBadTest, ReportsPpUnkownMacro) {
  // line 10: `NDEFINED
  EXPECT_NE(findEvent(EventType::PpUnkownMacro, std::string_view("NDEFINED"), 10, 0), nullptr) << "NDEFINED at line 10";
  // line 13: `imescale
  EXPECT_NE(findEvent(EventType::PpUnkownMacro, std::string_view("imescale"), 13, 0), nullptr) << "imescale at line 13";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
