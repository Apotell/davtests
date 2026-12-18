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
// Arguments: syntax_err06.hlc
// Source: tests/YosysTestSuite/errors/syntax_err06.v
//
// CompUnmatchedLabel: an end label shall be the same as the name of the block or declaration it closes
// (Sec 9.3.5, 23.2.1, 27.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SyntaxErr06Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "syntax_err06.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SyntaxErr06Test, ReportsCompUnmatchedLabel) {
  // line 3: begin : label1
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("label1"), 3, 9), nullptr) << "label1 at line 3";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
