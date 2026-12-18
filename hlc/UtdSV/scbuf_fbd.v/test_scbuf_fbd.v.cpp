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
// Arguments: scbuf_fbd.v.hlc
// Source: tests/UtdSV/scbuf_fbd.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ScbufFbdVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "scbuf_fbd.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ScbufFbdVTest, ReportsUnsupportedTypespec) {
  // line 100: dff_s #(16) ff_fbwr_wen_r3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 100, 1), nullptr)
      << "dff_s at line 100";
  // line 124: dff_s #(3) ff_fbwr_wl_r3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 124, 1), nullptr)
      << "dff_s at line 124";
  // line 137: dff_s #(78) ff_sctag_scdata_stdecc_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 137, 1), nullptr)
      << "dff_s at line 137";
  // line 153: dff_s #(156) ff_btu_scbuf_decc_r3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 153, 1), nullptr)
      << "dff_s at line 153";
  // line 164: dff_s #(1) ff_fbd_stdatasel_c4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 164, 1), nullptr)
      << "dff_s at line 164";
  // line 173: mux2ds #(624) mux_fb_array_din
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mux2ds"), 173, 1), nullptr)
      << "mux2ds at line 173";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
