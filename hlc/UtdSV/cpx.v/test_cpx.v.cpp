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
// Arguments: cpx.v.hlc
// Source: tests/UtdSV/cpx.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CpxVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cpx.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CpxVTest, ReportsUnsupportedTypespec) {
  // line 308: cpx_dp_array cpx_dp_array(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp_array"), 308, 4), nullptr)
      << "cpx_dp_array at line 308";
  // line 408: ccx_arbc arb0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 408, 4), nullptr)
      << "ccx_arbc at line 408";
  // line 476: ccx_arbc arb1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 476, 4), nullptr)
      << "ccx_arbc at line 476";
  // line 544: ccx_arbc arb2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 544, 4), nullptr)
      << "ccx_arbc at line 544";
  // line 612: ccx_arbc arb3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 612, 4), nullptr)
      << "ccx_arbc at line 612";
  // line 680: ccx_arbc arb4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 680, 4), nullptr)
      << "ccx_arbc at line 680";
  // line 748: ccx_arbc arb5(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 748, 4), nullptr)
      << "ccx_arbc at line 748";
  // line 816: ccx_arbc arb6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 816, 4), nullptr)
      << "ccx_arbc at line 816";
  // line 884: ccx_arbc arb7(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ccx_arbc"), 884, 4), nullptr)
      << "ccx_arbc at line 884";
  // line 952: cpx_buf_top buf_top(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_buf_top"), 952, 4), nullptr)
      << "cpx_buf_top at line 952";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
