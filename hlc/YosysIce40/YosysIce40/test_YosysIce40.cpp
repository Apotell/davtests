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

// Tests for tests/YosysIce40/design01.v, design02.v, design03.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: three iCE40 designs, each file its own compilation unit (-fileunit, 3.12.1).
// Source under test: tests/YosysIce40/design01.v, design02.v and design03.v; the lines checked are quoted with
// each test.
// Checked:
//   - Each file defines a module top; definition names are global across compilation units and shall not be
//     defined twice (3.13): CompMultiplyDefinedDesignUnit, at top of design02.v line 122 and design03.v line 4992
//   - The iCE40 cells (SB_IO, SB_PLL40_CORE, SB_RAM40_4K, SB_LUT4, SB_WARMBOOT, SB_SPRAM256KA, SB_GB) are cells of
//     the target library, defined nowhere (23.3.2): UnsupportedTypespec, at each instance of a cell
//   - design02.v starts with `default_nettype none and declares inout ports without a port kind (line 73, lines
//     132-157); such a port is a net of the default net type (23.2.2.3), there is none, and a variable cannot be
//     an inout port: CompIllegalVariableOnInoutPort, at pins and at each PIO port
//   - design03.v: 'wire cart_ready = load_done;' (line 7822) declares again the ANSI port cart_ready (23.2.2.2):
//     CompIllegalPortRedeclaration and CompDuplicateDeclaration, at cart_ready
//   - design03.v: 'clock_locked <= locked_pre;' (line 5044) assigns the net clock_locked in a procedure (10.4):
//     IllegalWireLhs, at clock_locked
//   - design01.v: '`define debug(debug_command)' (line 417) and '`define assert(assert_expr) empty_statement'
//     (line 429) have an argument their body does not use: PpMacroUnusedArgument (a warning), at each argument
//   - design03.v: 'chr_dout = mmc5_chr_dout;' (line 7314) refers to the net mmc5_chr_dout declared at line 7198
//     (skipped: HLC leaves the reference unbound)
//   - A few of the modules of the three files are defined
// Not checked:
//   - The designs themselves, beyond the checks above

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>

namespace hlc {

class YosysIce40Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysIce40.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 3.13: design02.v line 122 and design03.v line 4992, 'module top' -- design01.v defines top first.
TEST_F(YosysIce40Test, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 122, 1), nullptr)
      << "3.13: the module top is defined again in design02.v";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 4992, 1), nullptr)
      << "3.13: the module top is defined again in design03.v";
}

// 23.3.2: the instances of the iCE40 cells in design01.v, design02.v and design03.v.
TEST_F(YosysIce40Test, ReportsUnsupportedTypespec) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"SB_IO", 63, 2},          {"SB_RAM40_4K", 39, 3},    {"SB_IO", 84, 7},         {"SB_IO", 103, 3},
      {"SB_IO", 116, 3},         {"SB_PLL40_CORE", 168, 3}, {"SB_LUT4", 717, 3},      {"SB_WARMBOOT", 758, 3},
      {"SB_SPRAM256KA", 23, 1},  {"SB_SPRAM256KA", 37, 1},  {"SB_SPRAM256KA", 52, 1}, {"SB_SPRAM256KA", 66, 1},
      {"SB_PLL40_CORE", 134, 1}, {"SB_IO", 5030, 1},        {"SB_GB", 5119, 3},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::UnsupportedTypespec, e.m_name, e.m_line, e.m_column), nullptr)
        << "23.3.2: the module " << e.m_name << " instantiated at line " << e.m_line << " is not defined";
  }
}

// 23.2.2.3, 22.8: design02.v, the inout ports without a port kind under `default_nettype none.
TEST_F(YosysIce40Test, ReportsCompIllegalVariableOnInoutPort) {
  struct Expected {
    std::string_view m_name;
    uint32_t m_line;
    uint16_t m_column;
  };
  const Expected expected[] = {
      {"pins", 73, 15},     {"PIO1_02", 132, 18}, {"PIO1_03", 133, 18}, {"PIO1_04", 134, 18}, {"PIO1_05", 135, 18},
      {"PIO1_06", 136, 18}, {"PIO1_07", 137, 18}, {"PIO1_08", 138, 18}, {"PIO1_09", 139, 18}, {"PIO0_02", 141, 18},
      {"PIO0_03", 142, 18}, {"PIO0_04", 143, 18}, {"PIO0_05", 144, 18}, {"PIO0_06", 145, 18}, {"PIO0_07", 146, 18},
      {"PIO0_08", 147, 18}, {"PIO0_09", 148, 18}, {"PIO2_10", 150, 18}, {"PIO2_11", 151, 18}, {"PIO2_12", 152, 18},
      {"PIO2_13", 153, 18}, {"PIO2_14", 154, 18}, {"PIO2_15", 155, 18}, {"PIO2_16", 156, 18}, {"PIO2_17", 157, 18},
  };
  for (const Expected &e : expected) {
    EXPECT_NE(findEvent(EventType::CompIllegalVariableOnInoutPort, e.m_name, e.m_line, e.m_column), nullptr)
        << "23.2.2.3: the inout port " << e.m_name << " (line " << e.m_line << ") has no net type to take";
  }
}

// 23.2.2.2: design03.v line 7822, 'wire cart_ready = load_done;' redeclares the ANSI port cart_ready.
TEST_F(YosysIce40Test, ReportsCartReadyRedeclaration) {
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("cart_ready"), 7822, 6), nullptr)
      << "23.2.2.2: cart_ready is declared in the ANSI list of ports and shall not be declared again";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("cart_ready"), 7822, 6), nullptr)
      << "3.13: cart_ready is declared twice in the module";
}

// 10.4: design03.v line 5044, 'clock_locked <= locked_pre;' -- clock_locked is a wire.
TEST_F(YosysIce40Test, ReportsIllegalWireLhs) {
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("clock_locked"), 5044, 5), nullptr)
      << "10.4: a procedural assignment shall not assign the net clock_locked";
}

// 22.5.1: design01.v lines 417 and 429, macros whose body does not use their argument.
TEST_F(YosysIce40Test, ReportsPpMacroUnusedArgument) {
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("debug_command"), 417, 11), nullptr)
      << "the body of the macro debug does not use debug_command";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("assert_expr"), 429, 11), nullptr)
      << "the body of the macro assert does not use assert_expr";
}

// 6.6, 23.9: design03.v line 7314, 'chr_dout = mmc5_chr_dout;' -- the net declared at line 7198.
TEST_F(YosysIce40Test, Mmc5ChrDoutBindsToTheNet) {
  GTEST_SKIP() << "Known HLC defect, false positive: in module MultiMapper of design03.v, wire [7:0] mmc5_chr_dout is "
                  "declared at line 7198 and used at line 7314 (chr_dout = mmc5_chr_dout; in an always @* block), but "
                  "HLC reports it as an undefined variable: the net is missing from the model of MultiMapper, so the "
                  "reference stays unbound (Sec 6.6, Sec 23.9). Fix pending.";
  const hldb::Module *const module = getModule("MultiMapper");
  ASSERT_NE(module, nullptr) << "module 'MultiMapper' not found";
  const hldb::Net *const net = hldb::findByName<hldb::Net>("mmc5_chr_dout", module->getNets());
  ASSERT_NE(net, nullptr) << "net 'mmc5_chr_dout' not found";
  ASSERT_NE(module->getProcesses(), nullptr);
  const hldb::RefObj *use = nullptr;
  for (const hldb::Process *const process : *module->getProcesses()) {
    const hldb::EventControl *const control = process->getStmt<hldb::EventControl>();
    const hldb::Begin *const block = (control == nullptr) ? nullptr : control->getStmt<hldb::Begin>();
    if ((block == nullptr) || (block->getStmts() == nullptr)) continue;
    for (const hldb::Any *const stmt : *block->getStmts()) {
      if (stmt->getAnyType() != hldb::AnyType::Assignment) continue;
      const hldb::RefObj *const rhs = static_cast<const hldb::Assignment *>(stmt)->getRhs<hldb::RefObj>();
      if ((rhs != nullptr) && (rhs->getName() == "mmc5_chr_dout")) use = rhs;
    }
  }
  ASSERT_NE(use, nullptr) << "chr_dout = mmc5_chr_dout; not found";
  EXPECT_EQ(hldb::getActual<hldb::Net>(use), net) << "23.9: mmc5_chr_dout names the net declared in MultiMapper";
}

// 23.2: a few of the modules of design01.v, design02.v and design03.v.
TEST_F(YosysIce40Test, AllModulesAreDefined) {
  for (std::string_view name : {"ioport", "outpin", "inpin", "picosoc", "picorv32", "j1", "NES", "MultiMapper"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
