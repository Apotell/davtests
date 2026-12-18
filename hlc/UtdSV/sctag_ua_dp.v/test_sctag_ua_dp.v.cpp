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
// Arguments: sctag_ua_dp.v.hlc
// Source: tests/UtdSV/sctag_ua_dp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagUaDpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_ua_dp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagUaDpVTest, ReportsUnsupportedTypespec) {
  // line 121: mux2ds #(12) mux_used_c1 // 2-1 mux flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 121, 1), nullptr)
      << "mux2ds at line 121";
  // line 127: dff_s #(12) ff_used_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 127, 1), nullptr)
      << "dff_s at line 127";
  // line 133: dff_s #(13) ff_used_rd_c2 // vuad rd data c2 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 133, 1), nullptr)
      << "dff_s at line 133";
  // line 143: mux2ds #(13) mux_used_rd_c2 // rd data mux
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 143, 1), nullptr)
      << "mux2ds at line 143";
  // line 157: mux2ds #(12) mux_used_byp_c2c3 // Bypass mux c2/c3 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 157, 1), nullptr)
      << "mux2ds at line 157";
  // line 167: mux2ds #(12) mux_used_byp_c1 // Bypass mux without the critical component
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 167, 1), nullptr)
      << "mux2ds at line 167";
  // line 175: zzpar16 parity_used_rd ( .z(used_rd_parity_c2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 175, 1), nullptr)
      << "zzpar16 at line 175";
  // line 180: dff_s #(12) ff_used_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 180, 1), nullptr)
      << "dff_s at line 180";
  // line 196: zzpar16 parity_used_wr ( .z(parity_wr_c3[1]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 196, 1), nullptr)
      << "zzpar16 at line 196";
  // line 201: dff_s #(13) ff_used_c4 // vuad C4 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 201, 1), nullptr)
      << "dff_s at line 201";
  // line 208: mux2ds #(13) mux_wr_array_used_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 208, 1), nullptr)
      << "mux2ds at line 208";
  // line 217: mux2ds #(12) mux_used_byp_c4c5 // Bypass mux c4/c5 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 217, 1), nullptr)
      << "mux2ds at line 217";
  // line 224: dff_s #(13) ff_used_wr_c5 // Vuad C5 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 224, 1), nullptr)
      << "dff_s at line 224";
  // line 231: dff_s #(13) ff_used_wr_c6 // Vuad C6 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 231, 1), nullptr)
      << "dff_s at line 231";
  // line 248: mux2ds #(12) mux_alloc_c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 248, 1), nullptr)
      << "mux2ds at line 248";
  // line 253: dff_s #(12) ff_alloc_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 253, 1), nullptr)
      << "dff_s at line 253";
  // line 259: dff_s #(13) ff_alloc_rd_c2 // vuad rd data c2 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 259, 1), nullptr)
      << "dff_s at line 259";
  // line 270: mux2ds #(13) mux_alloc_rd_c2 // rd data mux
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 270, 1), nullptr)
      << "mux2ds at line 270";
  // line 288: mux2ds #(12) mux_alloc_byp_c2c3 // Bypass mux c2/c3 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 288, 1), nullptr)
      << "mux2ds at line 288";
  // line 298: mux2ds #(12) mux_alloc_byp_c1 // Bypass mux without the critical component
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 298, 1), nullptr)
      << "mux2ds at line 298";
  // line 305: zzpar16 parity_dir_rd ( .z(alloc_rd_parity_c2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 305, 1), nullptr)
      << "zzpar16 at line 305";
  // line 312: mux2ds #(12) mux_alloc_byp_c2_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 312, 1), nullptr)
      << "mux2ds at line 312";
  // line 317: dff_s #(12) ff_alloc_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 317, 1), nullptr)
      << "dff_s at line 317";
  // line 333: zzpar16 parity_dir_wr ( .z(parity_wr_c3[0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 333, 1), nullptr)
      << "zzpar16 at line 333";
  // line 338: dff_s #(13) ff_alloc_c4 // vuad C4 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 338, 1), nullptr)
      << "dff_s at line 338";
  // line 345: mux2ds #(13) mux_wr_array_alloc_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 345, 1), nullptr)
      << "mux2ds at line 345";
  // line 355: mux2ds #(12) mux_alloc_byp_c4c5 // Bypass mux c4/c5 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 355, 1), nullptr)
      << "mux2ds at line 355";
  // line 362: dff_s #(13) ff_alloc_wr_c5 // Vuad C5 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 362, 1), nullptr)
      << "dff_s at line 362";
  // line 370: dff_s #(13) ff_alloc_wr_c6 // Vuad C6 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 370, 1), nullptr)
      << "dff_s at line 370";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
