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
// Arguments: RiscV.hlc
// Source: tests/RiscV/src/test/verilog/vscale_hex_tb.v
//
// CmdMinusArgIgnored: the command-line option belongs to another tool and is ignored.
// CmdIncludePathDoesNotExist: an include directory given on the command line does not exist.
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class RiscVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "RiscV.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(RiscVTest, ReportsCmdMinusArgIgnored) {
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("-full64")), nullptr)
      << "-full64 on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("-notice")), nullptr)
      << "-notice on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("-line")), nullptr)
      << "-line on the command line";
  EXPECT_NE(findEvent(EventType::CmdMinusArgIgnored, std::string_view("-quiet")), nullptr)
      << "-quiet on the command line";
}

TEST_F(RiscVTest, ReportsCmdIncludePathDoesNotExist) {
  EXPECT_NE(findEvent(EventType::CmdIncludePathDoesNotExist), nullptr) << "on the command line";
}

TEST_F(RiscVTest, ReportsCompUndefinedSystemFunction) {
  // line 58: $vcdplusfile(vpdfile);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("vcdplusfile"), 58, 7), nullptr)
      << "vcdplusfile at line 58";
  // line 59: $vcdpluson();
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("vcdpluson"), 59, 7), nullptr)
      << "vcdpluson at line 59";
  // line 73: $vcdplusclose;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("vcdplusclose"), 73, 16), nullptr)
      << "vcdplusclose at line 73";
  // line 76: $vcdplusclose;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("vcdplusclose"), 76, 16), nullptr)
      << "vcdplusclose at line 76";
  // line 85: $vcdplusclose;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("vcdplusclose"), 85, 10), nullptr)
      << "vcdplusclose at line 85";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
