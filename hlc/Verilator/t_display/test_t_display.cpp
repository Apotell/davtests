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
// Arguments: t_display.hlc
// Source: tests/Verilator/t_display.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TDisplayTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_display.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TDisplayTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: nines, nines, quads, quads, wides, wides);";
  // line 91: nines, nines, quads, quads, wides, wides);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("nines"), 91, 16), nullptr)
      << "nines at line 91";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("nines"), 91, 23), nullptr)
      << "nines at line 91";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quads"), 91, 30), nullptr)
      << "quads at line 91";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quads"), 91, 37), nullptr)
      << "quads at line 91";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("wides"), 91, 44), nullptr)
      << "wides at line 91";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("wides"), 91, 51), nullptr)
      << "wides at line 91";
  // line 93: nines, nines, quads, quads, wides, wides);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("nines"), 93, 16), nullptr)
      << "nines at line 93";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("nines"), 93, 23), nullptr)
      << "nines at line 93";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quads"), 93, 30), nullptr)
      << "quads at line 93";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quads"), 93, 37), nullptr)
      << "quads at line 93";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("wides"), 93, 44), nullptr)
      << "wides at line 93";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("wides"), 93, 51), nullptr)
      << "wides at line 93";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
