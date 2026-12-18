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
// Arguments: sctag_dir_out.v.hlc
// Source: tests/UtdSV/sctag_dir_out.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SctagDirOutVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "sctag_dir_out.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SctagDirOutVTest, ReportsUnsupportedTypespec) {
  // line 53: mux2ds #(32) mux_rddata_out_c6(.dout (rddata_out_c6[31:0]) ,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 53, 1), nullptr)
      << "mux2ds at line 53";
  // line 59: zzpar16 par_row1_parity ( .z(row1_parity),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 59, 1), nullptr)
      << "zzpar16 at line 59";
  // line 66: zzpar16 par_row2_parity ( .z(row2_parity),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("zzpar16"), 66, 1), nullptr)
      << "zzpar16 at line 66";
  // line 78: dff_s #(1) ff_parity_vld
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 78, 1), nullptr) << "dff_s at line 78";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
