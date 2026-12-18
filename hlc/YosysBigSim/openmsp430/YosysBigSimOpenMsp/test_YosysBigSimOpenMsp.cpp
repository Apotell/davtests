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
// Arguments: YosysBigSimOpenMsp.hlc
// Source: tests/YosysBigSim/openmsp430/rtl/openMSP430_undefines.v
//
// PpUndefUnkownMacro: an attempt to undefine a text macro that was not defined can issue a warning
// (Sec 22.5.2).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysBigSimOpenMspTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysBigSimOpenMsp.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysBigSimOpenMspTest, ReportsPpUndefUnkownMacro) {
  // line 249: `undef PMEM_CUSTOM_AWIDTH
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("PMEM_CUSTOM_AWIDTH"), 249, 8), nullptr)
      << "PMEM_CUSTOM_AWIDTH at line 249";
  // line 250: `undef PMEM_CUSTOM_SIZE
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("PMEM_CUSTOM_SIZE"), 250, 8), nullptr)
      << "PMEM_CUSTOM_SIZE at line 250";
  // line 251: `undef DMEM_CUSTOM_AWIDTH
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("DMEM_CUSTOM_AWIDTH"), 251, 8), nullptr)
      << "DMEM_CUSTOM_AWIDTH at line 251";
  // line 252: `undef DMEM_CUSTOM_SIZE
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("DMEM_CUSTOM_SIZE"), 252, 8), nullptr)
      << "DMEM_CUSTOM_SIZE at line 252";
  // line 253: `undef PER_CUSTOM_AWIDTH
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("PER_CUSTOM_AWIDTH"), 253, 8), nullptr)
      << "PER_CUSTOM_AWIDTH at line 253";
  // line 254: `undef PER_CUSTOM_SIZE
  EXPECT_NE(findEvent(EventType::PpUndefUnkownMacro, std::string_view("PER_CUSTOM_SIZE"), 254, 8), nullptr)
      << "PER_CUSTOM_SIZE at line 254";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
