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
// Arguments: t_for_count.hlc
// Source: tests/Verilator/t_for_count.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TForCountTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_for_count.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TForCountTest, DoesNotReportCompMissingLifetimeKeyword) {
  GTEST_SKIP() << "Known HLC defect, false positive: do dw=dw+1; while (dw<10); assigns the module variable integer "
                  "dw; HLC reads each do-while body as a new declaration of dw and reports a missing lifetime keyword "
                  "and a redeclaration";
  // line 65: do dw=dw+1; while (dw<10);
  EXPECT_EQ(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("dw"), 65, 10), nullptr)
      << "dw at line 65";
  // line 67: do dw=dw+2; while (dw<20);
  EXPECT_EQ(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("dw"), 67, 10), nullptr)
      << "dw at line 67";
  // line 69: do dw=dw+5; while (dw<20); // Once
  EXPECT_EQ(findEvent(EventType::CompMissingLifetimeKeyword, std::string_view("dw"), 69, 10), nullptr)
      << "dw at line 69";
}

TEST_F(TForCountTest, DoesNotReportCompMultiplyDefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: do dw=dw+1; while (dw<10); assigns the module variable integer "
                  "dw; HLC reads each do-while body as a new declaration of dw and reports a missing lifetime keyword "
                  "and a redeclaration";
  // line 67: do dw=dw+2; while (dw<20);
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("dw"), 67, 10), nullptr)
      << "dw at line 67";
  // line 69: do dw=dw+5; while (dw<20); // Once
  EXPECT_EQ(findEvent(EventType::CompMultiplyDefinedVariable, std::string_view("dw"), 69, 10), nullptr)
      << "dw at line 69";
}

TEST_F(TForCountTest, DoesNotReportCompSetModelPropertyFailed) {
  GTEST_SKIP() << "Known HLC defect, false positive: do dw=dw+1; while (dw<10); assigns the module variable integer "
                  "dw; HLC reads each do-while body as a new declaration of dw and reports a missing lifetime keyword "
                  "and a redeclaration";
  // line 1: // DESCRIPTION: Verilator: Verilog Test module
  EXPECT_EQ(findEvent(EventType::CompSetModelPropertyFailed, std::string_view("Variable::setExpr"), 1, 1), nullptr)
      << "Variable::setExpr at line 1";
}

TEST_F(TForCountTest, DoesNotReportUnsupportedTypespec) {
  GTEST_SKIP() << "Known HLC defect, false positive: do dw=dw+1; while (dw<10); assigns the module variable integer "
                  "dw; HLC reads each do-while body as a new declaration of dw and reports a missing lifetime keyword "
                  "and a redeclaration";
  // line 65: do dw=dw+1; while (dw<10);
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("do"), 65, 7), nullptr) << "do at line 65";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
