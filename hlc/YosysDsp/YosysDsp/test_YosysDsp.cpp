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
//     (slowfil_fixedtaps.v line 21): PpCannotOpenIncludeFile, once in each including file, at each file name
//   - slowfil_srl_fixedtaps.v includes slowfil_srl.vh, which defines slowfil_srl a second time (slowfil_srl.v
//     defines it too); definition names shall not be defined twice (3.13): CompMultiplyDefinedDesignUnit, at
//     line 49 (the same line in both files)
//   - smplfir.v: 'o_val <= i_val + delayed;' (line 63) assigns o_val, declared 'output wire', and a procedural
//     assignment shall not assign a net (10.4): IllegalWireLhs, at o_val
//   - The nineteen modules are defined, and o_val of smplfir is a 16-bit net
// Not checked:
//   - The filters themselves, beyond the module definitions
//   - Which of the two definitions of slowfil_srl is kept: no check depends on it

#include <hlc/Events/EventDefinition.h>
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

// 22.4: lines 20-21, '`include' of files that are not in the test suite. Two files include fastfir.vh and
// firtap.vh at the same lines, so each report is told apart by the file holding the '`include'.
TEST_F(YosysDspTest, ReportsPpCannotOpenIncludeFile) {
  struct Expected {
    std::string_view m_file;
    std::string_view m_name;
    uint32_t m_line;
  };
  const Expected expected[] = {
      {"fastfir_dynamictaps.v", "fastfir.vh", 20}, {"fastfir_dynamictaps.v", "firtap.vh", 21},
      {"fastfir_fixedtaps.v", "fastfir.vh", 20},   {"fastfir_fixedtaps.v", "firtap.vh", 21},
      {"slowfil_fixedtaps.v", "slowfil.vh", 21},
  };
  for (const Expected &e : expected) {
    size_t count = 0;
    for (const Event *const event : findEvents(EventType::PpCannotOpenIncludeFile, e.m_line, 1)) {
      const EventArg *const where = event->getArgument(0);
      if ((where == nullptr) || (std::string_view(where->m_value) != e.m_name)) continue;
      const std::string_view file(where->m_file);
      if ((file.size() > e.m_file.size()) && (file.substr(file.size() - e.m_file.size()) == e.m_file) &&
          ((file[file.size() - e.m_file.size() - 1] == '/') || (file[file.size() - e.m_file.size() - 1] == '\\'))) {
        ++count;
      }
    }
    EXPECT_EQ(count, 1u) << "22.4: the file " << e.m_name << " included at " << e.m_file << " line " << e.m_line
                         << " does not exist";
  }
}

// 3.13: line 49, 'module slowfil_srl', in both slowfil_srl.v and slowfil_srl.vh (included by
// slowfil_srl_fixedtaps.v).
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
