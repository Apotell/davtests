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
// Arguments: scbuf.v.hlc
// Source: tests/UtdSV/scbuf.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ScbufVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "scbuf.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ScbufVTest, ReportsUnsupportedTypespec) {
  // line 200: bw_clk_cl_scbuf_cmp header(.cluster_grst_l(scbuf_grst_l),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_clk_cl_scbuf_cmp"), 200, 1), nullptr)
      << "bw_clk_cl_scbuf_cmp at line 200";
  // line 213: test_stub_scan tstub
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("test_stub_scan"), 213, 1), nullptr)
      << "test_stub_scan at line 213";
  // line 242: scbuf_slowsig_buf slowsig_buf1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("scbuf_slowsig_buf"), 242, 1), nullptr)
      << "scbuf_slowsig_buf at line 242";
  // line 256: scbuf_slowsig_buf slowsig_buf2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("scbuf_slowsig_buf"), 256, 1), nullptr)
      << "scbuf_slowsig_buf at line 256";
  // line 270: scbuf_slowsig_buf slowsig_buf3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("scbuf_slowsig_buf"), 270, 1), nullptr)
      << "scbuf_slowsig_buf at line 270";
  // line 286: scbuf_sig_buf scbuf_sig_buf
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("scbuf_sig_buf"), 286, 1), nullptr)
      << "scbuf_sig_buf at line 286";
  // line 307: scbuf_fbd fbd
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("scbuf_fbd"), 307, 1), nullptr)
      << "scbuf_fbd at line 307";
  // line 344: bw_r_rf16x160 fb_array4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 344, 1), nullptr)
      << "bw_r_rf16x160 at line 344";
  // line 445: bw_r_rf16x160 fb_array3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 445, 1), nullptr)
      << "bw_r_rf16x160 at line 445";
  // line 546: bw_r_rf16x160 fb_array2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 546, 1), nullptr)
      << "bw_r_rf16x160 at line 546";
  // line 647: bw_r_rf16x160 fb_array1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 647, 1), nullptr)
      << "bw_r_rf16x160 at line 647";
  // line 750: scbuf_rdmard rdmard
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("scbuf_rdmard"), 750, 1), nullptr)
      << "scbuf_rdmard at line 750";
  // line 772: bw_r_rf16x160 wb_array4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 772, 1), nullptr)
      << "bw_r_rf16x160 at line 772";
  // line 872: bw_r_rf16x160 wb_array3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 872, 1), nullptr)
      << "bw_r_rf16x160 at line 872";
  // line 972: bw_r_rf16x160 wb_array2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 972, 1), nullptr)
      << "bw_r_rf16x160 at line 972";
  // line 1072: bw_r_rf16x160 wb_array1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 1072, 1), nullptr)
      << "bw_r_rf16x160 at line 1072";
  // line 1174: scbuf_evict evict
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("scbuf_evict"), 1174, 1), nullptr)
      << "scbuf_evict at line 1174";
  // line 1243: bw_r_rf16x160 rdma_array4
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 1243, 1), nullptr)
      << "bw_r_rf16x160 at line 1243";
  // line 1344: bw_r_rf16x160 rdma_array3
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 1344, 1), nullptr)
      << "bw_r_rf16x160 at line 1344";
  // line 1445: bw_r_rf16x160 rdma_array2
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 1445, 1), nullptr)
      << "bw_r_rf16x160 at line 1445";
  // line 1546: bw_r_rf16x160 rdma_array1
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bw_r_rf16x160"), 1546, 1), nullptr)
      << "bw_r_rf16x160 at line 1546";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
