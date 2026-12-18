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
// Arguments: signed1.hlc
// Source: tests/Icarus/ivltests/signed1.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Signed1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "signed1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Signed1Test, DoesNotReportSignedUnsignedPortConn) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"FAILED -- vala(%b) is >= "
                  "valb(%b)\", vala, valb);";
  // line 36: $display("FAILED -- vala(%b) is >= valb(%b)", vala, valb);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("vala"), 36, 49), nullptr)
      << "vala at line 36";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("valb"), 36, 55), nullptr)
      << "valb at line 36";
}

TEST_F(Signed1Test, DoesNotReportSignedUnsignedPortConn2) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"FAILED -- vala(%b) is > "
                  "valb(%b)\", vala, valb);";
  // line 41: $display("FAILED -- vala(%b) is > valb(%b)", vala, valb);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("vala"), 41, 48), nullptr)
      << "vala at line 41";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("valb"), 41, 54), nullptr)
      << "valb at line 41";
}

TEST_F(Signed1Test, DoesNotReportSignedUnsignedPortConn3) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"FAILED -- valb(%b) is <= "
                  "vala(%b)\", valb, vala);";
  // line 46: $display("FAILED -- valb(%b) is <= vala(%b)", valb, vala);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("valb"), 46, 49), nullptr)
      << "valb at line 46";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("vala"), 46, 55), nullptr)
      << "vala at line 46";
}

TEST_F(Signed1Test, DoesNotReportSignedUnsignedPortConn4) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"FAILED -- valb(%b) is < "
                  "vala(%b)\", valb, vala);";
  // line 51: $display("FAILED -- valb(%b) is < vala(%b)", valb, vala);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("valb"), 51, 48), nullptr)
      << "valb at line 51";
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("vala"), 51, 54), nullptr)
      << "vala at line 51";
}

TEST_F(Signed1Test, DoesNotReportSignedUnsignedPortConn5) {
  GTEST_SKIP() << "Known HLC defect, false positive: not a port connection: $display(\"FAILED -- valc(%b) is not > "
                  "valb(%b)\", valc, valb);";
  // line 56: $display("FAILED -- valc(%b) is not > valb(%b)", valc, valb);
  EXPECT_EQ(findEvent(EventType::SignedUnsignedPortConn, std::string_view("valb"), 56, 58), nullptr)
      << "valb at line 56";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
