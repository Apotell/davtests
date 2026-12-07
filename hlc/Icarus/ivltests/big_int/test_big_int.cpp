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

// Diagnostics of big_int.v (Icarus/ivltests/big_int): each event HLC logs for this file and the rule behind it.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class BigIntTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "big_int.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The literal needs more bits than its size, so its value is truncated (IEEE 1800-2023 5.7.1).
TEST_F(BigIntTest, ReportsTruncatedLiterals) {
  // line 21: ref_val2 = 35'h7fffffffff;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, 21, 14), nullptr);
  // line 94: my_reg = 35'd 34359738369;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, 94, 12), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
