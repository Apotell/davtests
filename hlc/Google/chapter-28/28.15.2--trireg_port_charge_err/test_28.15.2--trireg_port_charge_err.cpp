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

// IEEE 1800-2023 Sec 28.15.2: "The strength of the drive resulting from a trireg net that is in the
// charge storage state (that is, a driver charged the net and then went to high impedance) shall be
// one of these three strengths: large, medium, or small. The specific strength associated with a
// particular trireg net shall be specified by the user in the net declaration. The default shall be
// medium." Syntax 23-4: net_port_header ::= [ port_direction ] net_port_type, and net_port_type ::=
// [ net_type ] data_type_or_implicit | [...], so a charge strength after trireg in a port
// declaration is a syntax error.
// Source: tests/Google/chapter-28/28.15.2--trireg_port_charge_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class TriregPortChargeErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "28.15.2--trireg_port_charge_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The line breaks the formal syntax (Annex A), so a syntax error is reported on it.
TEST_F(TriregPortChargeErrTest, SyntaxErrorOnErrLine) {
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 24, 25), nullptr) << "at '('";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
