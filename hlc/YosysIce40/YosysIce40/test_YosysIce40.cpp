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

// Three iCE40 designs, each file its own compilation unit (-fileunit; IEEE 1800-2023 Sec 3.12.1).
//
// Each file defines a module top. Definition names are global across compilation units and shall
// not be defined twice (Sec 3.13):
// - CompMultiplyDefinedDesignUnit for top at design02.v line 122 and design03.v line 4992.
//
// The iCE40 cells (SB_IO, SB_PLL40_CORE, SB_RAM40_4K, SB_LUT4, SB_WARMBOOT, SB_SPRAM256KA, SB_GB) are
// cells of the target library and are not defined. An instance shall name a module, interface, program or checker that
// is defined (Sec 23.3.2).
// - UnsupportedTypespec for each instance of a cell.
//
// design02.v starts with `default_nettype none, and declares inout ports without a port kind:
//   module ioport(input clk, inout [7:0] pins, ...);                  // line 73
//   module top(..., inout PIO1_02, ..., inout PIO2_17, ...);          // lines 132-157
// An inout port without a port kind is a net of the default net type (Sec 23.2.2.3); with
// `default_nettype none there is none, and a port of a variable kind cannot be an inout port:
// - CompIllegalVariableOnInoutPort for pins and for each PIO port.
//
// design03.v:
//   module top(..., output cart_ready, ...);   ...   wire cart_ready = load_done;   // lines 7797, 7822
// A port declared in an ANSI list of ports shall not be declared again in the module (Sec 23.2.2.2):
// - CompIllegalPortRedeclaration and CompDuplicateDeclaration for cart_ready at line 7822.
//   wire clock_locked; always @(posedge clock) clock_locked <= locked_pre;   // lines 5041-5044
// A procedural assignment shall not have a net as its lhs (Sec 10.4):
// - IllegalWireLhs for clock_locked at line 5044.
//
// design01.v defines macros with an argument their body does not use (the `else branches):
//   `define debug(debug_command)          // line 417
//   `define assert(assert_expr) empty_statement   // line 429
// - PpMacroUnusedArgument (warning) for debug_command and assert_expr.
//
// Source: tests/YosysIce40/design01.v, design02.v, design03.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysIce40Test, ReportsCompMultiplyDefinedDesignUnit) {
  // design02.v line 122 and design03.v line 4992: module top
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 122, 1), nullptr)
      << "top at line 122";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("top"), 4992, 1), nullptr)
      << "top at line 4992";
}

TEST_F(YosysIce40Test, ReportsUnsupportedTypespec) {
  // the instances of the iCE40 cells in design01.v, design02.v and design03.v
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
        << e.m_name << " at line " << e.m_line;
  }
}

TEST_F(YosysIce40Test, ReportsCompIllegalVariableOnInoutPort) {
  // design02.v: the inout ports under `default_nettype none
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
        << e.m_name << " at line " << e.m_line;
  }
}

TEST_F(YosysIce40Test, ReportsCartReadyRedeclaration) {
  // design03.v line 7822: wire cart_ready = load_done;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("cart_ready"), 7822, 6), nullptr)
      << "cart_ready at line 7822";
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("cart_ready"), 7822, 6), nullptr)
      << "cart_ready at line 7822";
}

TEST_F(YosysIce40Test, ReportsIllegalWireLhs) {
  // design03.v line 5044: clock_locked <= locked_pre;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("clock_locked"), 5044, 5), nullptr)
      << "clock_locked at line 5044";
}

TEST_F(YosysIce40Test, ReportsPpMacroUnusedArgument) {
  // design01.v lines 417 and 429
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("debug_command"), 417, 11), nullptr)
      << "debug_command at line 417";
  EXPECT_NE(findEvent(EventType::PpMacroUnusedArgument, std::string_view("assert_expr"), 429, 11), nullptr)
      << "assert_expr at line 429";
}

TEST_F(YosysIce40Test, Mmc5ChrDoutBindsToTheNet) {
  GTEST_SKIP() << "Known HLC defect, false positive: in module MultiMapper of design03.v, wire [7:0] mmc5_chr_dout is "
                  "declared at line 7198 and used at line 7314 (chr_dout = mmc5_chr_dout; in an always @* block), but "
                  "HLC reports it as an undefined variable: the net is missing from the model of MultiMapper, so the "
                  "reference stays unbound (Sec 6.6, Sec 23.9).";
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
  EXPECT_EQ(hldb::getActual<hldb::Net>(use), net);
}

TEST_F(YosysIce40Test, AllModulesAreDefined) {
  // a few of the modules of design01.v, design02.v and design03.v.
  for (std::string_view name : {"ioport", "outpin", "inpin", "picosoc", "picorv32", "j1", "NES", "MultiMapper"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
