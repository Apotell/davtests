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
//   interface bus_if;
//     logic req;
//   endinterface
//
//   program test;
//     bus_if b ();  // ERR
//   endprogram
//
// A program shall not contain instances of interfaces (IEEE 1800-2023 Sec 24.3; Syntax 24-1 has no
// interface_instantiation among the program items).
// The grammar of a program has no such item, so the source shall be rejected with a syntax error at
// the illegal item.
//
// Source: tests/Google/chapter-24/24.3--program_err_interface_instance.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ProgramErrInterfaceInstanceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.3--program_err_interface_instance.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ProgramErrInterfaceInstanceTest, ReportsSyntaxErrorOnInterfaceInstance) {
  // line 29: bus_if b ();
  EXPECT_NE(findEvent(EventType::PaSyntaxError, 29, 2), nullptr) << "syntax error at line 29";
}

TEST_F(ProgramErrInterfaceInstanceTest, ReportsCompProgramObsoleteUsage) {
  // HLC's own advisory warning on a program declaration; not a rule of the standard.
  // line 28: program test;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("test"), 28, 9), nullptr)
      << "test at line 28";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
