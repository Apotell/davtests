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
// Arguments: ac.hlc
// Source: tests/Verilator/t_sv_cpu_code/ac.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AcTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ac.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AcTest, ReportsUnsupportedTypespec) {
  // line 17: genbus_if.slave dbus,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("genbus_if::slave"), 17, 3), nullptr)
      << "genbus_if::slave at line 17";
  // line 18: pads_if.mp_ana padsif,
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("pads_if::mp_ana"), 18, 3), nullptr)
      << "pads_if::mp_ana at line 18";
  // line 40: ac_dig
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ac_dig"), 40, 3), nullptr)
      << "ac_dig at line 40";
  // line 58: ac_ana
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("ac_ana"), 58, 3), nullptr)
      << "ac_ana at line 58";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
