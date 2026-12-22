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

// Tests for tests/YosysDsp/*.v
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output.
//
// What to check: digital filters, each file its own compilation unit (-fileunit, 3.12.1).
// Source under test: tests/YosysDsp/*.v; the lines checked are quoted with each test.
// Checked:
//   - Three files include files that are not part of the test suite (22.4): '`include "fastfir.vh"' and '`include
//     "firtap.vh"' (fastfir_dynamictaps.v and fastfir_fixedtaps.v lines 20-21), '`include "slowfil.vh"'
//     (slowfil_fixedtaps.v line 21): PpCannotOpenIncludeFile, at each file name
//   - slowfil_srl_fixedtaps.v includes slowfil_srl.vh, which defines slowfil_srl a second time (slowfil_srl.v
//     defines it too); definition names shall not be defined twice (3.13): CompMultiplyDefinedDesignUnit, at
//     slowfil_srl.vh line 49
//   - smplfir.v: 'o_val <= i_val + delayed;' (line 63) assigns o_val, declared 'output wire', and a procedural
//     assignment shall not assign a net (10.4): IllegalWireLhs, at o_val
//   - The nineteen modules are defined, and o_val of smplfir is a 16-bit net
// Not checked:
//   - The filters themselves, beyond the module definitions

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/variable.h>

namespace hlc {

class YosysDspTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "YosysDsp.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

// 22.4: lines 20-21, '`include' of files that are not in the test suite.
TEST_F(YosysDspTest, ReportsPpCannotOpenIncludeFile) {
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("fastfir.vh"), 20, 1), nullptr)
      << "22.4: the included file fastfir.vh does not exist";
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("firtap.vh"), 21, 1), nullptr)
      << "22.4: the included file firtap.vh does not exist";
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("slowfil.vh"), 21, 1), nullptr)
      << "22.4: the included file slowfil.vh does not exist";
}

// 3.13: slowfil_srl.vh line 49, 'module slowfil_srl' -- slowfil_srl.v defines it too.
TEST_F(YosysDspTest, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("slowfil_srl"), 49, 1), nullptr)
      << "3.13: the module slowfil_srl is defined twice";
}

// 10.4: smplfir.v line 63, 'o_val <= i_val + delayed;' -- o_val is declared 'output wire'.
TEST_F(YosysDspTest, ReportsIllegalWireLhs) {
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o_val"), 63, 4), nullptr)
      << "10.4: a procedural assignment shall not assign the net o_val";
}

// 23.2: one module per file.
TEST_F(YosysDspTest, AllModulesAreDefined) {
  for (std::string_view name :
       {"boxcar", "delayw", "dspswitch", "fastfir", "fastfir_dynamictaps", "fastfir_fixedtaps", "firtap", "genericfir",
        "iiravg", "lfsr", "lfsr_fib", "lfsr_gal", "shalfband", "slowfil", "slowfil_fixedtaps", "slowfil_srl",
        "slowfil_srl_fixedtaps", "slowsymf", "smplfir"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

// 23.2.2.3: smplfir.v line 52, 'output wire [(OW-1):0] o_val;' with the parameter OW = IW+1 = 16.
TEST_F(YosysDspTest, SmplfirOValIsANet) {
  const hldb::Module *const module = getModule("smplfir");
  ASSERT_NE(module, nullptr) << "module 'smplfir' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("o_val", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'o_val' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "6.9.1: o_val is 16 bits wide";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("o_val", module->getVariables()), nullptr)
        << "6.5: o_val is a net, not a variable";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
