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
// Arguments: StructVar.hlc
// Source: tests/StructVar/dut.sv
//
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class StructVarTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "StructVar.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(StructVarTest, ReportsCompUndefinedSystemFunction) {
  // line 75: $vpi_decompiler(test);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("vpi_decompiler"), 75, 3), nullptr)
      << "vpi_decompiler at line 75";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
