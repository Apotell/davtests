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
// Arguments: sctag_vuad_dpm.v.hlc
// Source: tests/UtdSV/sctag_vuad_dpm.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagVuadDpmVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_vuad_dpm.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagVuadDpmVTest, ReportsUnsupportedTypespec) {
  // line 90: mux2ds #(26) mux_diag_out_c2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 90, 1), nullptr)
      << "mux2ds at line 90";
  // line 97: dff_s #(26) ff_diag_out_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 97, 1), nullptr) << "dff_s at line 97";
  // line 104: dff_s #(26) ff_diag_out_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 104, 1), nullptr)
      << "dff_s at line 104";
  // line 111: dff_s #(26) ff_diag_out_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 111, 1), nullptr)
      << "dff_s at line 111";
  // line 118: dff_s #(26) ff_diag_out_c6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 118, 1), nullptr)
      << "dff_s at line 118";
  // line 125: dff_s #(26) ff_diag_out_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 125, 1), nullptr)
      << "dff_s at line 125";
  // line 132: dff_s #(26) ff_diag_out_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 132, 1), nullptr)
      << "dff_s at line 132";
  // line 153: dff_s #(4) ff_parity_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 153, 1), nullptr)
      << "dff_s at line 153";
  // line 161: dff_s #(4) ff_parity_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 161, 1), nullptr)
      << "dff_s at line 161";
  // line 168: dff_s #(4) ff_parity_c5
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 168, 1), nullptr)
      << "dff_s at line 168";
  // line 175: dff_s #(4) ff_parity_c6
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 175, 1), nullptr)
      << "dff_s at line 175";
  // line 182: dff_s #(4) ff_vuad_syndrome_c7
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 182, 1), nullptr)
      << "dff_s at line 182";
  // line 189: dff_s #(4) ff_vuad_syndrome_c8
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 189, 1), nullptr)
      << "dff_s at line 189";
  // line 196: dff_s #(4) ff_vuad_syndrome_c9
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 196, 1), nullptr)
      << "dff_s at line 196";
  // line 214: dff_s #(26) ff_arbdata_wr_data_c3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 214, 1), nullptr)
      << "dff_s at line 214";
  // line 224: mux2ds #(26) mux_lhs_bistordiag_data
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 224, 1), nullptr)
      << "mux2ds at line 224";
  // line 234: dff_s #(26) ff_bistordiag_ua_data
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 234, 1), nullptr)
      << "dff_s at line 234";
  // line 243: mux2ds #(26) mux_rhs_bistordiag_data
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 243, 1), nullptr)
      << "mux2ds at line 243";
  // line 253: dff_s #(26) ff_bistordiag_vd_data
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 253, 1), nullptr)
      << "dff_s at line 253";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
