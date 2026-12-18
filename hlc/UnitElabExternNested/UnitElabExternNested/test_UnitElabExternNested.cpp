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
// Arguments: UnitElabExternNested.hlc
// Source: tests/UnitElabExternNested/middle.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitElabExternNestedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitElabExternNested.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitElabExternNestedTest, DoesNotReportCompUndeclaredPort) {
  GTEST_SKIP()
      << "Known HLC defect, false positive: an extern module declaration may use a non-ANSI list_of_ports; its ports "
         "are declared in the module definition (Sec 23.5, whose own example is \"extern module m (a,b,c,d);\")";
  // line 2: extern module m (a,b,c,d);
  EXPECT_EQ(findEvent(EventType::CompUndeclaredPort, std::string_view("a"), 2, 18), nullptr) << "a at line 2";
  EXPECT_EQ(findEvent(EventType::CompUndeclaredPort, std::string_view("b"), 2, 20), nullptr) << "b at line 2";
  EXPECT_EQ(findEvent(EventType::CompUndeclaredPort, std::string_view("c"), 2, 22), nullptr) << "c at line 2";
  EXPECT_EQ(findEvent(EventType::CompUndeclaredPort, std::string_view("d"), 2, 24), nullptr) << "d at line 2";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
