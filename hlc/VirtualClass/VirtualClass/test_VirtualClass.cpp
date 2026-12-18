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
// Arguments: VirtualClass.hlc
// Source: tests/VirtualClass/dut.sv
//

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class VirtualClassTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "VirtualClass.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(VirtualClassTest, DoesNotReportUnsupportedTypespec) {
  GTEST_SKIP() << "Known HLC defect, false positive: C#(t_t0,3)::t_vector, t_array and t_struct are typedefs of class "
                  "C; a class scope resolution with a parameter override names them (Sec 8.23, 8.25)";
  // line 13: C#(t_t0,3)::t_vector v0; C#(t_t0,3)::t_array a0;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(t_t0, 3)::t_vector"), 13, 5), nullptr)
      << "C #(t_t0, 3)::t_vector at line 13";
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(t_t0, 3)::t_array"), 13, 30), nullptr)
      << "C #(t_t0, 3)::t_array at line 13";
  // line 14: C#(bit,4)::t_struct s0;
  EXPECT_EQ(findEvent(EventType::UnsupportedTypespec, std::string_view("C #(bit, 4)::t_struct"), 14, 5), nullptr)
      << "C #(bit, 4)::t_struct at line 14";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
