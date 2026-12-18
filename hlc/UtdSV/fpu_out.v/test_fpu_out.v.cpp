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
// Arguments: fpu_out.v.hlc
// Source: tests/UtdSV/fpu_out.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class FpuOutVTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "fpu_out.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FpuOutVTest, ReportsUnsupportedTypespec) {
  // line 147: fpu_out_ctl fpu_out_ctl (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_out_ctl"), 147, 1), nullptr)
      << "fpu_out_ctl at line 147";
  // line 171: fpu_out_dp fpu_out_dp (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("fpu_out_dp"), 171, 1), nullptr)
      << "fpu_out_dp at line 171";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
