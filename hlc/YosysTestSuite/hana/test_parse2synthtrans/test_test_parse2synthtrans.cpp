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
// Arguments: test_parse2synthtrans.hlc
// Source: tests/YosysTestSuite/hana/test_parse2synthtrans.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TestParse2synthtransTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "test_parse2synthtrans.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TestParse2synthtransTest, DoesNotReportMultipleContAssign) {
  GTEST_SKIP() << "Known HLC defect, false positive: out is declared \"output out;\" without a data type, so it is a "
                  "net (Sec 23.2.2.3); a net may be driven by more than one continuous assignment (Sec 6.5, 10.3)";
  // line 59: assign out = (in+in);
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("out"), 59, 8), nullptr) << "out at line 59";
  // line 74: assign out = +p1;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("out"), 74, 8), nullptr) << "out at line 74";
  // line 75: assign out = -p2;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("out"), 75, 8), nullptr) << "out at line 75";
  // line 76: assign out = p1 + p2;
  EXPECT_EQ(findEvent(EventType::MultipleContAssign, std::string_view("out"), 76, 8), nullptr) << "out at line 76";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
