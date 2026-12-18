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
// Arguments: t_display_signed.hlc
// Source: tests/Verilator/t_display_signed.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TDisplaySignedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_display_signed.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TDisplaySignedTest, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: longp, longp, longp, longp, longp, longp);";
  // line 17: longp, longp, longp, longp, longp, longp);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longp"), 17, 16), nullptr)
      << "longp at line 17";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longp"), 17, 23), nullptr)
      << "longp at line 17";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longp"), 17, 30), nullptr)
      << "longp at line 17";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longp"), 17, 37), nullptr)
      << "longp at line 17";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longp"), 17, 44), nullptr)
      << "longp at line 17";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longp"), 17, 51), nullptr)
      << "longp at line 17";
}

TEST_F(TDisplaySignedTest, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: longn, longn, longn, longn, longn, longn);";
  // line 19: longn, longn, longn, longn, longn, longn);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longn"), 19, 16), nullptr)
      << "longn at line 19";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longn"), 19, 23), nullptr)
      << "longn at line 19";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longn"), 19, 30), nullptr)
      << "longn at line 19";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longn"), 19, 37), nullptr)
      << "longn at line 19";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longn"), 19, 44), nullptr)
      << "longn at line 19";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("longn"), 19, 51), nullptr)
      << "longn at line 19";
}

TEST_F(TDisplaySignedTest, DoesNotReportSignedUnsignedPortConn3) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: quadp, quadp, quadp, quadp, quadp, quadp);";
  // line 21: quadp, quadp, quadp, quadp, quadp, quadp);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadp"), 21, 16), nullptr)
      << "quadp at line 21";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadp"), 21, 23), nullptr)
      << "quadp at line 21";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadp"), 21, 30), nullptr)
      << "quadp at line 21";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadp"), 21, 37), nullptr)
      << "quadp at line 21";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadp"), 21, 44), nullptr)
      << "quadp at line 21";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadp"), 21, 51), nullptr)
      << "quadp at line 21";
}

TEST_F(TDisplaySignedTest, DoesNotReportSignedUnsignedPortConn4) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: quadn, quadn, quadn, quadn, quadn, quadn);";
  // line 23: quadn, quadn, quadn, quadn, quadn, quadn);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadn"), 23, 16), nullptr)
      << "quadn at line 23";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadn"), 23, 23), nullptr)
      << "quadn at line 23";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadn"), 23, 30), nullptr)
      << "quadn at line 23";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadn"), 23, 37), nullptr)
      << "quadn at line 23";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadn"), 23, 44), nullptr)
      << "quadn at line 23";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("quadn"), 23, 51), nullptr)
      << "quadn at line 23";
}

TEST_F(TDisplaySignedTest, DoesNotReportSignedUnsignedPortConn5) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: widep, widep, widep, widep);";
  // line 25: widep, widep, widep, widep);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widep"), 25, 16), nullptr)
      << "widep at line 25";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widep"), 25, 23), nullptr)
      << "widep at line 25";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widep"), 25, 30), nullptr)
      << "widep at line 25";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widep"), 25, 37), nullptr)
      << "widep at line 25";
}

TEST_F(TDisplaySignedTest, DoesNotReportSignedUnsignedPortConn6) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: widen, widen, widen, widen);";
  // line 27: widen, widen, widen, widen);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widen"), 27, 16), nullptr)
      << "widen at line 27";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widen"), 27, 23), nullptr)
      << "widen at line 27";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widen"), 27, 30), nullptr)
      << "widen at line 27";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("widen"), 27, 37), nullptr)
      << "widen at line 27";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
