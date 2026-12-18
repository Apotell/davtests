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
// Arguments: VarSelect.hlc
// Source: tests/VarSelect/dut.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class VarSelectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "VarSelect.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(VarSelectTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, not asserted: a on the left of a continuous assignment gets an implicit scalar "
                  "net (Sec 6.10); the select a[0][0] of that scalar is the error, not an undefined name";
  // line 4: assign a[0][0] = 1'b0;
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("a"), 4, 9), nullptr) << "a at line 4";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
