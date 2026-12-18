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
// Arguments: sctag_vd_dp.v.hlc
// Source: tests/UtdSV/sctag_vd_dp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagVdDpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_vd_dp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagVdDpVTest, ReportsUnsupportedTypespec) {
  // line 117: mux2ds #(12) mux_valid_c1 // 2-1 mux flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 117, 1), nullptr)
      << "mux2ds at line 117";
  // line 123: dff_s #(12) ff_valid_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 123, 1), nullptr)
      << "dff_s at line 123";
  // line 129: dff_s #(13) ff_valid_rd_c2 // vuad rd data c2 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 129, 1), nullptr)
      << "dff_s at line 129";
  // line 139: mux2ds #(13) mux_valid_rd_c2 // rd data mux
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 139, 1), nullptr)
      << "mux2ds at line 139";
  // line 153: mux2ds #(12) mux_valid_byp_c2c3 // Bypass mux c2/c3 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 153, 1), nullptr)
      << "mux2ds at line 153";
  // line 163: mux2ds #(12) mux_valid_byp_c1 // Bypass mux without the critical component
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 163, 1), nullptr)
      << "mux2ds at line 163";
  // line 170: zzpar16 parity_vld_rd ( .z(valid_rd_parity_c2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 170, 1), nullptr)
      << "zzpar16 at line 170";
  // line 176: dff_s #(12) ff_valid_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 176, 1), nullptr)
      << "dff_s at line 176";
  // line 193: zzpar16 parity_vld_wr ( .z(parity_wr_c3[3]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 193, 1), nullptr)
      << "zzpar16 at line 193";
  // line 199: dff_s #(13) ff_valid_c4 // vuad C4 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 199, 1), nullptr)
      << "dff_s at line 199";
  // line 206: mux2ds #(13) mux_wr_array_valid_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 206, 1), nullptr)
      << "mux2ds at line 206";
  // line 216: mux2ds #(12) mux_valid_byp_c4c5 // Bypass mux c4/c5 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 216, 1), nullptr)
      << "mux2ds at line 216";
  // line 224: dff_s #(13) ff_valid_wr_c5 // Vuad C5 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 224, 1), nullptr)
      << "dff_s at line 224";
  // line 230: dff_s #(13) ff_valid_wr_c6 // Vuad C6 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 230, 1), nullptr)
      << "dff_s at line 230";
  // line 251: mux2ds #(12) mux_dirty_c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 251, 1), nullptr)
      << "mux2ds at line 251";
  // line 256: dff_s #(12) ff_dirty_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 256, 1), nullptr)
      << "dff_s at line 256";
  // line 262: dff_s #(13) ff_dirty_rd_c2 // vuad rd data c2 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 262, 1), nullptr)
      << "dff_s at line 262";
  // line 271: mux2ds #(13) mux_dirty_rd_c2 // rd data mux
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 271, 1), nullptr)
      << "mux2ds at line 271";
  // line 286: mux2ds #(12) mux_dirty_byp_c2c3 // Bypass mux c2/c3 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 286, 1), nullptr)
      << "mux2ds at line 286";
  // line 296: mux2ds #(12) mux_dirty_byp_c1 // Bypass mux without the critical component
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 296, 1), nullptr)
      << "mux2ds at line 296";
  // line 303: zzpar16 parity_dir_rd ( .z(dirty_rd_parity_c2),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 303, 1), nullptr)
      << "zzpar16 at line 303";
  // line 311: mux2ds #(12) mux_dirty_byp_c2_in
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 311, 1), nullptr)
      << "mux2ds at line 311";
  // line 317: dff_s #(12) ff_dirty_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 317, 1), nullptr)
      << "dff_s at line 317";
  // line 335: zzpar16 parity_dir_wr ( .z(parity_wr_c3[2]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 335, 1), nullptr)
      << "zzpar16 at line 335";
  // line 341: dff_s #(13) ff_dirty_c4 // vuad C4 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 341, 1), nullptr)
      << "dff_s at line 341";
  // line 352: mux2ds #(13) mux_wr_array_dirty_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 352, 1), nullptr)
      << "mux2ds at line 352";
  // line 361: mux2ds #(12) mux_dirty_byp_c4c5 // Bypass mux c4/c5 to c1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 361, 1), nullptr)
      << "mux2ds at line 361";
  // line 368: dff_s #(13) ff_dirty_wr_c5 // Vuad C5 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 368, 1), nullptr)
      << "dff_s at line 368";
  // line 375: dff_s #(13) ff_dirty_wr_c6 // Vuad C6 flop
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 375, 1), nullptr)
      << "dff_s at line 375";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
