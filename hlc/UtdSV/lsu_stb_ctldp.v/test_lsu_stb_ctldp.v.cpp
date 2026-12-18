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
// Arguments: lsu_stb_ctldp.v.hlc
// Source: tests/UtdSV/lsu_stb_ctldp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class LsuStbCtldpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "lsu_stb_ctldp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LsuStbCtldpVTest, ReportsUnsupportedTypespec) {
  // line 81: clken_buf stb0_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 81, 4), nullptr)
      << "clken_buf at line 81";
  // line 91: clken_buf stb1_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 91, 4), nullptr)
      << "clken_buf at line 91";
  // line 101: clken_buf stb2_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 101, 4), nullptr)
      << "clken_buf at line 101";
  // line 111: clken_buf stb3_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 111, 4), nullptr)
      << "clken_buf at line 111";
  // line 121: clken_buf stb4_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 121, 4), nullptr)
      << "clken_buf at line 121";
  // line 131: clken_buf stb5_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 131, 4), nullptr)
      << "clken_buf at line 131";
  // line 141: clken_buf stb6_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 141, 4), nullptr)
      << "clken_buf at line 141";
  // line 151: clken_buf stb7_clkbuf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("clken_buf"), 151, 4), nullptr)
      << "clken_buf at line 151";
  // line 171: dff_s #(5) ff_spec_write_0 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 171, 3), nullptr)
      << "dff_s at line 171";
  // line 191: dff_s #(5) ff_spec_write_1 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 191, 3), nullptr)
      << "dff_s at line 191";
  // line 211: dff_s #(5) ff_spec_write_2 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 211, 3), nullptr)
      << "dff_s at line 211";
  // line 230: dff_s #(5) ff_spec_write_3 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 230, 3), nullptr)
      << "dff_s at line 230";
  // line 249: dff_s #(5) ff_spec_write_4 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 249, 3), nullptr)
      << "dff_s at line 249";
  // line 268: dff_s #(5) ff_spec_write_5 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 268, 3), nullptr)
      << "dff_s at line 268";
  // line 287: dff_s #(5) ff_spec_write_6 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 287, 3), nullptr)
      << "dff_s at line 287";
  // line 307: dff_s #(5) ff_spec_write_7 (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 307, 3), nullptr)
      << "dff_s at line 307";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
