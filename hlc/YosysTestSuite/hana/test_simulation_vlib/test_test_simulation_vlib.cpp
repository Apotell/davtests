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
// Arguments: test_simulation_vlib.hlc
// Source: tests/YosysTestSuite/hana/test_simulation_vlib.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TestSimulationVlibTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "test_simulation_vlib.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TestSimulationVlibTest, ReportsUnsupportedTypespec) {
  // line 9: BUF synth_BUF_0(.in(synth_net_1), .out(out
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 9, 1), nullptr) << "BUF at line 9";
  // line 11: DIV1 synth_DIV(.in1(in1), .in2(in2), .rem(synth_net_0), .out(synth_net_1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("DIV1"), 11, 1), nullptr) << "DIV1 at line 11";
  // line 38: AND2 synth_AND(.in({synth_net_0, synth_net_1}), .
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 38, 1), nullptr) << "AND2 at line 38";
  // line 40: AND2 synth_AND_0(.in({synth_net_3, synth_net_4}), .out(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 40, 1), nullptr) << "AND2 at line 40";
  // line 42: AND2 synth_AND_1(.in({synth_net_6, synth_net_7}), .out(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 42, 1), nullptr) << "AND2 at line 42";
  // line 44: AND2 synth_AND_2(.in({synth_net_9, synth_net_10}), .out(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("AND2"), 44, 1), nullptr) << "AND2 at line 44";
  // line 46: BUF synth_BUF(.in(synth_net), .out(synth_net_0));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 46, 1), nullptr) << "BUF at line 46";
  // line 47: BUF
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 47, 1), nullptr) << "BUF at line 47";
  // line 49: BUF synth_BUF_1(.in(synth_net_8)
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 49, 1), nullptr) << "BUF at line 49";
  // line 51: BUF synth_BUF_2(.in(tmp), .out(synth_net_9));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("BUF"), 51, 1), nullptr) << "BUF at line 51";
  // line 52: MUX2 synth_MUX(.
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("MUX2"), 52, 1), nullptr) << "MUX2 at line 52";
  // line 54: MUX2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("MUX2"), 54, 1), nullptr) << "MUX2 at line 54";
  // line 57: FF synth_FF(.d(synth_net_11), .clk(clk), .q(data));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("FF"), 57, 1), nullptr) << "FF at line 57";
  // line 58: VCC synth_VCC(.out(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 58, 1), nullptr) << "VCC at line 58";
  // line 60: VCC synth_VCC_0(.out(synth_net_1));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 60, 1), nullptr) << "VCC at line 60";
  // line 61: VCC synth_VCC_1(.out(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 61, 1), nullptr) << "VCC at line 61";
  // line 63: VCC synth_VCC_2(.out(synth_net_10));
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("VCC"), 63, 1), nullptr) << "VCC at line 63";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
