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
// Arguments: scdata_periph_io.v.hlc
// Source: tests/UtdSV/scdata_periph_io.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ScdataPeriphIoVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "scdata_periph_io.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ScdataPeriphIoVTest, ReportsUnsupportedTypespec) {
  // line 40: dff_s #(624) ff_scbuf_scdata_fbdecc_c5 (.q(scbuf_scdata_fbdecc_c5[623:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 40, 4), nullptr) << "dff_s at line 40";
  // line 44: dff_s #(624) ff_scdata_scbuf_decc_out_c7 (.q(scdata_scbuf_decc_out_c7[623:0]),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 44, 4), nullptr) << "dff_s at line 44";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
