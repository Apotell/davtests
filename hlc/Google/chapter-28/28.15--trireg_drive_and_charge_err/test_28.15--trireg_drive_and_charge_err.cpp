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

// IEEE 1800-2023 Sec 28.15: "The tri0, tri1, supply0, and supply1 net types [...] shall generate
// signals with specific strength levels. The trireg declaration [...] can specify either of two
// signal strength levels other than a default strength level." Syntax 6-2: net_type [
// drive_strength | charge_strength ] [ vectored | scalared ] data_type_or_implicit [ delay3 ]
// list_of_net_decl_assignments, so a drive strength after the charge strength is a syntax error.
// Source: tests/Google/chapter-28/28.15--trireg_drive_and_charge_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TriregDriveAndChargeErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.15--trireg_drive_and_charge_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(TriregDriveAndChargeErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 26, 17), nullptr) << "at '('";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
