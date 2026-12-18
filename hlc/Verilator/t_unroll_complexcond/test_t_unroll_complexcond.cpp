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
// Arguments: t_unroll_complexcond.hlc
// Source: tests/Verilator/t_unroll_complexcond.v
//
// CompUndefinedSystemFunction: the called system task is neither one the standard defines nor one
// registered by the user, so the call cannot be resolved (Sec 20.1, 21).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TUnrollComplexcondTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "t_unroll_complexcond.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TUnrollComplexcondTest, ReportsCompUndefinedSystemFunction) {
  // line 34: j = 0; for (i=$c32("1"); i<3; ++i) j++;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c32"), 34, 21), nullptr)
      << "c32 at line 34";
  // line 36: j = 0; for (i=1; i<$c32("3"); ++i) j++;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c32"), 36, 26), nullptr)
      << "c32 at line 36";
  // line 38: j = 0; for (i=1; i<3; i=i+$c32("1")) j++;
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, std::string_view("c32"), 38, 33), nullptr)
      << "c32 at line 38";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
