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
// Arguments: YosysIce40.hlc
// Source: tests/YosysIce40/design01.v
// Source: tests/YosysIce40/design03.v
// Source: tests/YosysIce40/design02.v
//
// PpMacroUnusedArgument: the formal argument of the text macro is not used in its body (Sec 22.5.1).
// CompIllegalPortRedeclaration: an ANSI port declaration describes the port completely; the port identifier
// shall not be redeclared, in part or in full, inside the module body (Sec 23.2.2.2).
// CompDuplicateDeclaration: within a name space it shall be illegal to declare a name twice (Sec 3.13).
// CompMultiplyDefinedDesignUnit: module and interface names share the definitions name space, which spans
// all compilation units (Sec 3.13), so a second definition with the same name collides with the first.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class YosysIce40Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysIce40.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(YosysIce40Test, ReportsPpMacroUnusedArgument) {
  // design01.v:417: `define debug(debug_command)
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("debug_command"), 417, 11), nullptr)
      << "debug_command at design01.v:417";
  // design01.v:429: `define assert(assert_expr) empty_statement
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("assert_expr"), 429, 11), nullptr)
      << "assert_expr at design01.v:429";
}

TEST_F(YosysIce40Test, ReportsCompIllegalPortRedeclaration) {
  // design03.v:7822: wire cart_ready = load_done;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("cart_ready"), 7822, 6), nullptr)
      << "cart_ready at design03.v:7822";
}

TEST_F(YosysIce40Test, ReportsCompDuplicateDeclaration) {
  // design03.v:7822: wire cart_ready = load_done;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("cart_ready"), 7822, 6), nullptr)
      << "cart_ready at design03.v:7822";
}

TEST_F(YosysIce40Test, ReportsCompMultiplyDefinedDesignUnit) {
  // design02.v:122: module top(input pclk, output D1, output D2, output D3, output D4, output D5,
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 122, 1), nullptr)
      << "top at design02.v:122";
  // design03.v:4992: module top (
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 4992, 1), nullptr)
      << "top at design03.v:4992";
}

TEST_F(YosysIce40Test, ReportsUnsupportedTypespec) {
  // design01.v:63: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 63, 2), nullptr)
      << "SB_IO at design01.v:63";
  // design02.v:39: SB_RAM40_4K #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_RAM40_4K"), 39, 3), nullptr)
      << "SB_RAM40_4K at design02.v:39";
  // design02.v:84: SB_IO #(.PIN_TYPE(6'b1001_01)) _io (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 84, 7), nullptr)
      << "SB_IO at design02.v:84";
  // design02.v:103: SB_IO #(.PIN_TYPE(6'b0101_01)) _io (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 103, 3), nullptr)
      << "SB_IO at design02.v:103";
  // design02.v:116: SB_IO #(.PIN_TYPE(6'b0000_00)) _io (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 116, 3), nullptr)
      << "SB_IO at design02.v:116";
  // design02.v:717: SB_LUT4 #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_LUT4"), 717, 3), nullptr)
      << "SB_LUT4 at design02.v:717";
  // design02.v:168: SB_PLL40_CORE #(.FEEDBACK_PATH("SIMPLE"),
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_PLL40_CORE"), 168, 3), nullptr)
      << "SB_PLL40_CORE at design02.v:168";
  // design02.v:758: SB_WARMBOOT _sb_warmboot (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_WARMBOOT"), 758, 3), nullptr)
      << "SB_WARMBOOT at design02.v:758";
  // design03.v:23: SB_SPRAM256KA ram00
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_SPRAM256KA"), 23, 1), nullptr)
      << "SB_SPRAM256KA at design03.v:23";
  // design03.v:37: SB_SPRAM256KA ram01
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_SPRAM256KA"), 37, 1), nullptr)
      << "SB_SPRAM256KA at design03.v:37";
  // design03.v:52: SB_SPRAM256KA ram10
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_SPRAM256KA"), 52, 1), nullptr)
      << "SB_SPRAM256KA at design03.v:52";
  // design03.v:66: SB_SPRAM256KA ram11
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_SPRAM256KA"), 66, 1), nullptr)
      << "SB_SPRAM256KA at design03.v:66";
  // design03.v:134: SB_PLL40_CORE #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_PLL40_CORE"), 134, 1), nullptr)
      << "SB_PLL40_CORE at design03.v:134";
  // design03.v:5030: SB_IO #(
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_IO"), 5030, 1), nullptr)
      << "SB_IO at design03.v:5030";
  // design03.v:5119: SB_GB ce_buf (
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("SB_GB"), 5119, 3), nullptr)
      << "SB_GB at design03.v:5119";
}

TEST_F(YosysIce40Test, ReportsIllegalWireLhs) {
  // design03.v:5044: clock_locked <= locked_pre;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("clock_locked"), 5044, 5), nullptr)
      << "clock_locked at design03.v:5044";
}

TEST_F(YosysIce40Test, DoesNotReportCompIllegalVariableOnInoutPort) {
  GTEST_SKIP() << "Known HLC defect, false positive: the inout ports pins and PIO1_* are declared without a data type, "
                  "so they are nets (Sec 23.2.2.3); mmc5_chr_dout is declared as a wire in the same module "
                  "(MultiMapper, line 7198) before its use on line 7314";
  // design02.v:73: inout [7:0] pins,
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("pins"), 73, 15), nullptr)
      << "pins at design02.v:73";
  // design02.v:132: inout PIO1_02, // PMOD 1
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_02"), 132, 18), nullptr)
      << "PIO1_02 at design02.v:132";
  // design02.v:133: inout PIO1_03, // PMOD 2
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_03"), 133, 18), nullptr)
      << "PIO1_03 at design02.v:133";
  // design02.v:134: inout PIO1_04, // PMOD 3
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_04"), 134, 18), nullptr)
      << "PIO1_04 at design02.v:134";
  // design02.v:135: inout PIO1_05, // PMOD 4
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_05"), 135, 18), nullptr)
      << "PIO1_05 at design02.v:135";
  // design02.v:136: inout PIO1_06, // PMOD 5
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_06"), 136, 18), nullptr)
      << "PIO1_06 at design02.v:136";
  // design02.v:137: inout PIO1_07, // PMOD 6
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_07"), 137, 18), nullptr)
      << "PIO1_07 at design02.v:137";
  // design02.v:138: inout PIO1_08, // PMOD 7
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_08"), 138, 18), nullptr)
      << "PIO1_08 at design02.v:138";
  // design02.v:139: inout PIO1_09, // PMOD 8
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO1_09"), 139, 18), nullptr)
      << "PIO1_09 at design02.v:139";
  // design02.v:141: inout PIO0_02, // HDR1 1
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_02"), 141, 18), nullptr)
      << "PIO0_02 at design02.v:141";
  // design02.v:142: inout PIO0_03, // HDR1 2
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_03"), 142, 18), nullptr)
      << "PIO0_03 at design02.v:142";
  // design02.v:143: inout PIO0_04, // HDR1 3
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_04"), 143, 18), nullptr)
      << "PIO0_04 at design02.v:143";
  // design02.v:144: inout PIO0_05, // HDR1 4
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_05"), 144, 18), nullptr)
      << "PIO0_05 at design02.v:144";
  // design02.v:145: inout PIO0_06, // HDR1 5
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_06"), 145, 18), nullptr)
      << "PIO0_06 at design02.v:145";
  // design02.v:146: inout PIO0_07, // HDR1 6
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_07"), 146, 18), nullptr)
      << "PIO0_07 at design02.v:146";
  // design02.v:147: inout PIO0_08, // HDR1 7
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_08"), 147, 18), nullptr)
      << "PIO0_08 at design02.v:147";
  // design02.v:148: inout PIO0_09, // HDR1 8
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO0_09"), 148, 18), nullptr)
      << "PIO0_09 at design02.v:148";
  // design02.v:150: inout PIO2_10, // HDR2 1
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_10"), 150, 18), nullptr)
      << "PIO2_10 at design02.v:150";
  // design02.v:151: inout PIO2_11, // HDR2 2
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_11"), 151, 18), nullptr)
      << "PIO2_11 at design02.v:151";
  // design02.v:152: inout PIO2_12, // HDR2 3
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_12"), 152, 18), nullptr)
      << "PIO2_12 at design02.v:152";
  // design02.v:153: inout PIO2_13, // HDR2 4
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_13"), 153, 18), nullptr)
      << "PIO2_13 at design02.v:153";
  // design02.v:154: inout PIO2_14, // HDR2 5
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_14"), 154, 18), nullptr)
      << "PIO2_14 at design02.v:154";
  // design02.v:155: inout PIO2_15, // HDR2 6
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_15"), 155, 18), nullptr)
      << "PIO2_15 at design02.v:155";
  // design02.v:156: inout PIO2_16, // HDR2 7
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_16"), 156, 18), nullptr)
      << "PIO2_16 at design02.v:156";
  // design02.v:157: inout PIO2_17, // HDR2 8
  EXPECT_EQ(findEvent(EventType::CompIllegalVariableOnInoutPort, std::string_view("PIO2_17"), 157, 18), nullptr)
      << "PIO2_17 at design02.v:157";
}

TEST_F(YosysIce40Test, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: the inout ports pins and PIO1_* are declared without a data type, "
                  "so they are nets (Sec 23.2.2.3); mmc5_chr_dout is declared as a wire in the same module "
                  "(MultiMapper, line 7198) before its use on line 7314";
  // design03.v:7314: chr_dout = mmc5_chr_dout;
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("mmc5_chr_dout"), 7314, 16), nullptr)
      << "mmc5_chr_dout at design03.v:7314";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
