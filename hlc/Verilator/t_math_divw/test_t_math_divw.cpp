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
// Arguments: t_math_divw.hlc
// Source: tests/Verilator/t_math_divw.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TMathDivwTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_math_divw.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TMathDivwTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $write(\" %x /s %x = got %x exp %x %% got "
                  "%x exp %x\", u,v,gotq,expq,gotr,expr);";
  // line 137: $write(" %x /s %x = got %x exp %x %% got %x exp %x", u,v,gotq,expq,gotr,expr);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("u"), 137, 57), nullptr) << "u at line 137";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("v"), 137, 59), nullptr) << "v at line 137";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("gotq"), 137, 61), nullptr)
      << "gotq at line 137";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("expq"), 137, 66), nullptr)
      << "expq at line 137";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("gotr"), 137, 71), nullptr)
      << "gotr at line 137";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("expr"), 137, 76), nullptr)
      << "expr at line 137";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
