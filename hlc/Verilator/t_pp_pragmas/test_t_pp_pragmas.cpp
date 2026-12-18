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
// Arguments: t_pp_pragmas.hlc
// Source: tests/Verilator/t_pp_pragmas.v
//
// PpUnkownMacro: a text macro shall be defined before it is used (Sec 22.5.1); `verilog, `remove_gatenames,
// `remove_netnames and the misspelled names are not defined macros, nor directives of Clause 22.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TPpPragmasTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_pp_pragmas.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TPpPragmasTest, ReportsPpUnkownMacro) {
  // line 7: `verilog
  EXPECT_NE(findEvent(EventType::PpUnkownMacro, std::string_view("verilog"), 7, 0), nullptr) << "verilog at line 7";
  // line 40: `remove_gatenames
  EXPECT_NE(findEvent(EventType::PpUnkownMacro, std::string_view("remove_gatenames"), 40, 0), nullptr)
      << "remove_gatenames at line 40";
  // line 42: `remove_netnames
  EXPECT_NE(findEvent(EventType::PpUnkownMacro, std::string_view("remove_netnames"), 42, 0), nullptr)
      << "remove_netnames at line 42";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
