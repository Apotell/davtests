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
// Arguments: i2c_fdp.v.hlc
// Source: tests/UtdSV/i2c_fdp.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class I2cFdpVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "i2c_fdp.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(I2cFdpVTest, ReportsUnsupportedTypespec) {
  // line 109: dff_ns #(`IOB_CPU_WIDTH) iob_cpx_req_cq_ff (.din(iob_cpx_req_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 109, 4), nullptr)
      << "dff_ns at line 109";
  // line 116: dff_ns #(`CPX_WIDTH) iob_cpx_data_cq_ff (.din(iob_cpx_data_next),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 116, 4), nullptr)
      << "dff_ns at line 116";
  // line 121: dff_ns #(`CPX_WIDTH) iob_cpx_data_ca_ff (.din(iob_cpx_data_cq),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_ns"), 121, 4), nullptr)
      << "dff_ns at line 121";
  // line 133: dffe_ns #(`IOB_INT_BUF_WIDTH) int_buf_dout_d1_ff (.din(int_buf_dout),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 133, 4), nullptr)
      << "dffe_ns at line 133";
  // line 148: dffe_ns #(`IOB_IO_BUF_WIDTH) io_buf_dout_d1_ff (.din(io_buf_dout),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dffe_ns"), 148, 4), nullptr)
      << "dffe_ns at line 148";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
