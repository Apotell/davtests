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
// Arguments: BasicOh.hlc
// Source: tests/oh/stdlib/hdl/oh_abs.v
// Source: tests/oh/stdlib/hdl/oh_add.v
// Source: tests/oh/stdlib/hdl/oh_buffer.v
// Source: tests/oh/stdlib/hdl/oh_clockgate.v
// Source: tests/oh/stdlib/hdl/oh_clockmux.v
// Source: tests/oh/stdlib/hdl/oh_csa42.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9); none of these names is declared where it is used (Sec 6.10 implicit nets do not apply).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BasicOhTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BasicOh.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BasicOhTest, ReportsUnsupportedTypespec) {
  // stdlib/hdl/oh_abs.v:25: asic_abs #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_abs"), 25, 3), nullptr)
      << "asic_abs at stdlib/hdl/oh_abs.v:25";
  // stdlib/hdl/oh_add.v:31: asic_add #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_add"), 31, 3), nullptr)
      << "asic_add at stdlib/hdl/oh_add.v:31";
  // stdlib/hdl/oh_buffer.v:23: asic_buffer #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_buffer"), 23, 6), nullptr)
      << "asic_buffer at stdlib/hdl/oh_buffer.v:23";
  // stdlib/hdl/oh_clockgate.v:37: asic_clockgate #(.TYPE(TYPE))
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_clockgate"), 37, 3), nullptr)
      << "asic_clockgate at stdlib/hdl/oh_clockgate.v:37";
  // stdlib/hdl/oh_clockmux.v:24: asic_clockmux #(.TYPE(TYPE),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("asic_clockmux"), 24, 3), nullptr)
      << "asic_clockmux at stdlib/hdl/oh_clockmux.v:24";
  // Sampled: 16 more reports of this diagnostic are not checked here.
}

TEST_F(BasicOhTest, ReportsCompUndefinedVariable) {
  // stdlib/hdl/oh_csa42.v:59: for (i=1;i<N;i=i+1) begin
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 8), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 16), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 18), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 59, 12), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:59";
  // stdlib/hdl/oh_csa42.v:62: .cout (carry_out[i]),
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 62, 27), nullptr)
      << "i at stdlib/hdl/oh_csa42.v:62";
  // Sampled: 29 more reports of this diagnostic are not checked here.
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
