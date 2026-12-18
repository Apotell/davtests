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
// Arguments: cpx_dp_halfarray.v.hlc
// Source: tests/UtdSV/cpx_dp_halfarray.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CpxDpHalfarrayVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cpx_dp_halfarray.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CpxDpHalfarrayVTest, ReportsUnsupportedTypespec) {
  // line 111: cpx_dp0 cpx_dp0(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp0"), 111, 4), nullptr)
      << "cpx_dp0 at line 111";
  // line 137: cpx_dp2 cpx_dp2(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp2"), 137, 4), nullptr)
      << "cpx_dp2 at line 137";
  // line 162: cpx_dp4 cpx_dp4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp4"), 162, 4), nullptr)
      << "cpx_dp4 at line 162";
  // line 187: cpx_dp6 cpx_dp6(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("cpx_dp6"), 187, 4), nullptr)
      << "cpx_dp6 at line 187";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
