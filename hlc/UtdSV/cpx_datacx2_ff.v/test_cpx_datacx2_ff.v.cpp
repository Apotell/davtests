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
// Arguments: cpx_datacx2_ff.v.hlc
// Source: tests/UtdSV/cpx_datacx2_ff.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CpxDatacx2FfVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cpx_datacx2_ff.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CpxDatacx2FfVTest, ReportsUnsupportedTypespec) {
  // line 58: dff_s #(`CPX_WIDTH) dff_ccx_data_spc(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 58, 4), nullptr) << "dff_s at line 58";
  // line 72: dff_s #(1) dff_ccx_datardy_spc(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("dff_s"), 72, 7), nullptr) << "dff_s at line 72";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
