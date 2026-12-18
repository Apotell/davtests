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
// Arguments: pcx.v.hlc
// Source: tests/UtdSV/pcx.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PcxVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pcx.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PcxVTest, ReportsUnsupportedTypespec) {
  // line 301: pcx_dp_array pcx_dp_array(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp_array"), 301, 4), nullptr)
      << "pcx_dp_array at line 301";
  // line 396: ccx_arb arb0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arb"), 396, 1), nullptr)
      << "ccx_arb at line 396";
  // line 484: ccx_arb arb1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arb"), 484, 1), nullptr)
      << "ccx_arb at line 484";
  // line 571: ccx_arb arb2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arb"), 571, 1), nullptr)
      << "ccx_arb at line 571";
  // line 658: ccx_arb arb3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arb"), 658, 1), nullptr)
      << "ccx_arb at line 658";
  // line 746: ccx_arb arb4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arb"), 746, 1), nullptr)
      << "ccx_arb at line 746";
  // line 822: pcx_buf_top pcx_buf_top(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_buf_top"), 822, 4), nullptr)
      << "pcx_buf_top at line 822";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
