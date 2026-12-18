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
// Arguments: pcx_data_px2.v.hlc
// Source: tests/UtdSV/pcx_data_px2.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PcxDataPx2VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pcx_data_px2.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PcxDataPx2VTest, ReportsUnsupportedTypespec) {
  // line 60: dff_s #(`PCX_WIDTH) dff_cpx_data(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 60, 4), nullptr) << "dff_s at line 60";
  // line 72: dff_s #(1) dff_cpx_datardy(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 72, 7), nullptr) << "dff_s at line 72";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
