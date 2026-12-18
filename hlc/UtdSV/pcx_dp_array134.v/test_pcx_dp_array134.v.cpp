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
// Arguments: pcx_dp_array134.v.hlc
// Source: tests/UtdSV/pcx_dp_array134.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PcxDpArray134VTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pcx_dp_array134.v.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PcxDpArray134VTest, ReportsUnsupportedTypespec) {
  // line 107: pcx_dp1 pcx_dp1(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp1"), 107, 4), nullptr)
      << "pcx_dp1 at line 107";
  // line 135: pcx_dp3 pcx_dp3(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp3"), 135, 4), nullptr)
      << "pcx_dp3 at line 135";
  // line 164: pcx_dp4 pcx_dp4(/*AUTOINST*/
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pcx_dp4"), 164, 4), nullptr)
      << "pcx_dp4 at line 164";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
