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
// Arguments: BadLabel.hlc
// Source: tests/BadLabel/dut.sv
//
// CompUnmatchedLabel: an end label shall be the same as the name of the declaration or block it closes
// (Sec 3.4, 9.3.5, 23.2.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BadLabelTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BadLabel.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BadLabelTest, ReportsCompUnmatchedLabel) {
  // line 1: package pack;
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("pack"), 1, 1), nullptr) << "pack at line 1";
  // line 4: class c;
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("c"), 4, 1), nullptr) << "c at line 4";
  // line 7: interface intf;
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("intf"), 7, 11), nullptr) << "intf at line 7";
  // line 17: (* test_interface2 *) interface itf3;
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("itf3"), 17, 35), nullptr) << "itf3 at line 17";
  // line 23: module test ();
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("test"), 23, 1), nullptr) << "test at line 23";
  // line 30: begin : dummy_label
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("dummy_label"), 30, 12), nullptr)
      << "dummy_label at line 30";
  // line 37: module sub2();
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("sub2"), 37, 4), nullptr) << "sub2 at line 37";
  // line 42: fork : n1
  EXPECT_NE(findEvent(EventType::CompUnmatchedLabel, std::string_view("n1"), 42, 11), nullptr) << "n1 at line 42";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
