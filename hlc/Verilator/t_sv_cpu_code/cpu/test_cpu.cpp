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
// Arguments: cpu.hlc
// Source: tests/Verilator/t_sv_cpu_code/cpu.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CpuTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "cpu.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CpuTest, ReportsUnsupportedTypespec) {
  // line 223: mPreAdrDecode_resp busproperty;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("mPreAdrDecode_resp"), 223, 3), nullptr)
      << "mPreAdrDecode_resp at line 223";
  // line 18: genbus_if.master dbus,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("genbus_if::master"), 18, 3), nullptr)
      << "genbus_if::master at line 18";
}

TEST_F(CpuTest, ReportsCompUndefinedVariable) {
  // line 80: if ( i < $size(rom) )
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("rom"), 80, 26), nullptr) << "rom at line 80";
  // line 81: irom[i] = rom[i];
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("rom"), 81, 23), nullptr) << "rom at line 81";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
