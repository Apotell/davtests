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
// Arguments: flatten_three_tb_v.hlc
// Source: tests/Zachjs/basic/flatten_three_tb.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FlattenThreeTbVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "flatten_three_tb_v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FlattenThreeTbVTest, ReportsUnsupportedTypespec) {
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A1"), 3, 5), nullptr) << "A1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A2"), 4, 5), nullptr) << "A2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A3"), 5, 5), nullptr) << "A3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("A4"), 6, 5), nullptr) << "A4 at line 6";
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B1"), 3, 5), nullptr) << "B1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B2"), 4, 5), nullptr) << "B2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B3"), 5, 5), nullptr) << "B3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("B4"), 6, 5), nullptr) << "B4 at line 6";
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C1"), 3, 5), nullptr) << "C1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C2"), 4, 5), nullptr) << "C2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C3"), 5, 5), nullptr) << "C3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("C4"), 6, 5), nullptr) << "C4 at line 6";
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D1"), 3, 5), nullptr) << "D1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D2"), 4, 5), nullptr) << "D2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D3"), 5, 5), nullptr) << "D3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D4"), 6, 5), nullptr) << "D4 at line 6";
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("E1"), 3, 5), nullptr) << "E1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("E2"), 4, 5), nullptr) << "E2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("E3"), 5, 5), nullptr) << "E3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("E4"), 6, 5), nullptr) << "E4 at line 6";
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("F1"), 3, 5), nullptr) << "F1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("F2"), 4, 5), nullptr) << "F2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("F3"), 5, 5), nullptr) << "F3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("F4"), 6, 5), nullptr) << "F4 at line 6";
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("G1"), 3, 5), nullptr) << "G1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("G2"), 4, 5), nullptr) << "G2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("G3"), 5, 5), nullptr) << "G3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("G4"), 6, 5), nullptr) << "G4 at line 6";
  // line 3: tag``1 tag``one(.clock(clock), .in(in), .out(tag``one_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("H1"), 3, 5), nullptr) << "H1 at line 3";
  // line 4: tag``2 tag``two(.clock(clock), .in(in), .out(tag``two_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("H2"), 4, 5), nullptr) << "H2 at line 4";
  // line 5: tag``3 tag``thr(.clock(clock), .in(in), .out(tag``thr_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("H3"), 5, 5), nullptr) << "H3 at line 5";
  // line 6: tag``4 tag``fou(.clock(clock), .in(in), .out(tag``fou_out));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("H4"), 6, 5), nullptr) << "H4 at line 6";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
