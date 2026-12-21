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

// A construct that is illegal in a program (IEEE 1800-2023 Sec 24.3):
//
//   primitive inv_udp (output y, input a);
//     table
//       0 : 1;
//       1 : 0;
//     endtable
//   endprimitive
//
//   program test (input logic a, output wire y);
//     inv_udp u1 (y, a);  // ERR
//   endprogram
//
// A program shall not contain UDPs (IEEE 1800-2023 Sec 24.3; Syntax 24-1 has no udp_instantiation among
// the program items).
// The grammar of a program has no such item, so the source shall be rejected with a syntax error at
// the illegal item.
//
// Source: tests/Google/chapter-24/24.3--program_err_udp_instance.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrUdpInstanceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_udp_instance.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrUdpInstanceTest, ReportsSyntaxErrorOnUdpInstance) {
  // line 32: inv_udp u1 (y, a);
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 32, 2), nullptr) << "syntax error at line 32";
}

TEST_F(ProgramErrUdpInstanceTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 31: program test (input logic a, output wire y);
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 31, 9), nullptr)
      << "test at line 31";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
