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
// Arguments: pinout_h.hlc
// Source: tests/Verilator/t_sv_cpu_code/pinout_h.sv
//
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PinoutHTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "pinout_h.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PinoutHTest, ReportsCompUndefinedVariable) {
  // line 35: '{default:0, id:PINID_A0, padtype:PADTYPE_GPIO, aux:1},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_A0"), 35, 23), nullptr)
      << "PINID_A0 at line 35";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 35, 43), nullptr)
      << "PADTYPE_GPIO at line 35";
  // line 36: '{default:0, id:PINID_A1, padtype:PADTYPE_GPIO},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_A1"), 36, 23), nullptr)
      << "PINID_A1 at line 36";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 36, 43), nullptr)
      << "PADTYPE_GPIO at line 36";
  // line 37: '{default:0, id:PINID_A2, padtype:PADTYPE_GPIO},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_A2"), 37, 23), nullptr)
      << "PINID_A2 at line 37";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 37, 43), nullptr)
      << "PADTYPE_GPIO at line 37";
  // line 38: '{default:0, id:PINID_D0, padtype:PADTYPE_GPIO},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_D0"), 38, 23), nullptr)
      << "PINID_D0 at line 38";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 38, 43), nullptr)
      << "PADTYPE_GPIO at line 38";
  // line 39: '{default:0, id:PINID_VDD0, padtype:PADTYPE_VDD},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_VDD0"), 39, 23), nullptr)
      << "PINID_VDD0 at line 39";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_VDD"), 39, 43), nullptr)
      << "PADTYPE_VDD at line 39";
  // line 40: '{default:0, id:PINID_GND0, padtype:PADTYPE_GND}
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_GND0"), 40, 23), nullptr)
      << "PINID_GND0 at line 40";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GND"), 40, 43), nullptr)
      << "PADTYPE_GND at line 40";
  // line 55: '{PINID_A0, PADTYPE_GPIO, 0},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_A0"), 55, 5), nullptr)
      << "PINID_A0 at line 55";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 55, 17), nullptr)
      << "PADTYPE_GPIO at line 55";
  // line 56: '{PINID_A1, PADTYPE_GPIO, 0},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_A1"), 56, 5), nullptr)
      << "PINID_A1 at line 56";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 56, 17), nullptr)
      << "PADTYPE_GPIO at line 56";
  // line 57: '{PINID_A2, PADTYPE_GPIO, 0},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_A2"), 57, 5), nullptr)
      << "PINID_A2 at line 57";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 57, 17), nullptr)
      << "PADTYPE_GPIO at line 57";
  // line 58: '{PINID_D0, PADTYPE_GPIO, 0},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_D0"), 58, 5), nullptr)
      << "PINID_D0 at line 58";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GPIO"), 58, 17), nullptr)
      << "PADTYPE_GPIO at line 58";
  // line 59: '{PINID_VDD0, PADTYPE_VDD, 0},
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_VDD0"), 59, 5), nullptr)
      << "PINID_VDD0 at line 59";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_VDD"), 59, 17), nullptr)
      << "PADTYPE_VDD at line 59";
  // line 60: '{PINID_GND0, PADTYPE_GND , 0}
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PINID_GND0"), 60, 5), nullptr)
      << "PINID_GND0 at line 60";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("PADTYPE_GND"), 60, 17), nullptr)
      << "PADTYPE_GND at line 60";
}

TEST_F(PinoutHTest, ReportsUnsupportedTypespec) {
  // line 20: t_pinid id;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_pinid"), 20, 2), nullptr)
      << "t_pinid at line 20";
  // line 21: t_padtype padtype;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("t_padtype"), 21, 2), nullptr)
      << "t_padtype at line 21";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
