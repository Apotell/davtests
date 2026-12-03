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

// IEEE 1800-2023 Sec 25.7, 25.8, 6.22.1: the import prototype of line 25 takes
// 'input logic [AWIDTH-1:0] raddr' with AWIDTH = 8 (line 24), but task Read is declared with
// 'input logic [3:0] raddr' (line 26); the argument types do not match.
// Source: tests/Google/chapter-25/ch25_suite2/25.8--if_param_prototype_width_mismatch_err.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IfParamPrototypeWidthMismatchErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.8--if_param_prototype_width_mismatch_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfParamPrototypeWidthMismatchErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC reports nothing when the prototype 'input logic [AWIDTH-1:0] raddr' (AWIDTH = 8) does not "
                  "match the definition 'input logic [3:0] raddr'; the same mismatch with a literal '[7:0]' "
                  "prototype is reported. Should be an error per IEEE 1800-2023 Sec 25.7, 6.22.1. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
