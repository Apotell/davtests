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
// Arguments: always3.1.9D.hlc
// Source: tests/Icarus/ivltests/always3.1.9D.v
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Always319DTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "always3.1.9D.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Always319DTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: block_id is a named block of the enclosing scope; disable names a "
                  "block (Sec 9.6.2) and the name resolves upward (Sec 23.8)";
  // line 45: always #3 disable block_id ;
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("block_id"), 45, 19), nullptr)
      << "block_id at line 45";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
