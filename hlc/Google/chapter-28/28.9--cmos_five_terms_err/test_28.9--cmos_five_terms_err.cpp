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

// IEEE 1800-2023 Sec 28.9: "The cmos and rcmos switches shall have a data input, a data output, and
//   two
// control inputs." Syntax 28-1: cmos_switch_instance ::= [ name_of_instance ] ( output_terminal ,
// input_terminal , ncontrol_terminal , pcontrol_terminal ), so five terminals are a syntax error.
// Source: tests/Google/chapter-28/28.9--cmos_five_terms_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CmosFiveTermsErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.9--cmos_five_terms_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(CmosFiveTermsErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 22), nullptr) << "at ','";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
