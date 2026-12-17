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
// Arguments: Compl1001.hlc
// Source: tests/Compl1001/comp1001.v
//
// CompAssignmentTruncation: the right-hand side has more significant bits than the target; the most
// significant bits are truncated (Sec 10.7).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Compl1001Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Compl1001.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Compl1001Test, ReportsCompAssignmentTruncation) {
  // line 280: r3 = 32'h587f;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r3"), 280, 8), nullptr)
      << "r3 at line 280";
  // line 283: r6 = 32'h4e49;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r6"), 283, 8), nullptr)
      << "r6 at line 283";
  // line 284: r7 = 32'h6794;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r7"), 284, 8), nullptr)
      << "r7 at line 284";
  // line 289: r12 = 32'h3d89;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r12"), 289, 9), nullptr)
      << "r12 at line 289";
  // line 290: r13 = 32'h76ab;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r13"), 290, 9), nullptr)
      << "r13 at line 290";
  // Sampled: 122 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
