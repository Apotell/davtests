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

// Digital filters, each file its own compilation unit (-fileunit; IEEE 1800-2023 Sec 3.12.1).
//
// Three files include files that are not part of the test suite (Sec 22.4):
//   `include "fastfir.vh"   // fastfir_dynamictaps.v and fastfir_fixedtaps.v line 20
//   `include "firtap.vh"    // fastfir_dynamictaps.v and fastfir_fixedtaps.v line 21
//   `include "slowfil.vh"   // slowfil_fixedtaps.v line 21
// - PpCannotOpenIncludeFile for each.
//
// slowfil_srl_fixedtaps.v includes slowfil_srl.vh, which defines slowfil_srl a second time (slowfil_srl.v
// defines it too). Definition names shall not be defined twice (Sec 3.13):
// - CompMultiplyDefinedDesignUnit for slowfil_srl at slowfil_srl.vh line 49.
//
// smplfir.v: output wire [(OW-1):0] o_val; ... always @(posedge i_clk) if (i_ce) o_val <= i_val + delayed;
// A procedural assignment shall not have a net as its lhs (Sec 10.4):
// - IllegalWireLhs for o_val at line 63.
//
// Source: tests/YosysDsp/*.v

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/unsupported_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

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

TEST_F(YosysDspTest, ReportsPpCannotOpenIncludeFile) {
  // lines 20-21
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("fastfir.vh"), 20, 1), nullptr)
      << "fastfir.vh at line 20";
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("firtap.vh"), 21, 1), nullptr)
      << "firtap.vh at line 21";
  EXPECT_NE(findEvent(EventType::PpCannotOpenIncludeFile, std::string_view("slowfil.vh"), 21, 1), nullptr)
      << "slowfil.vh at line 21";
}

TEST_F(YosysDspTest, ReportsCompMultiplyDefinedDesignUnit) {
  // slowfil_srl.vh line 49: module slowfil_srl
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("slowfil_srl"), 49, 1), nullptr)
      << "slowfil_srl at line 49";
}

TEST_F(YosysDspTest, ReportsIllegalWireLhs) {
  // smplfir.v line 63: o_val <= i_val + delayed;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("o_val"), 63, 4), nullptr) << "o_val at line 63";
}

TEST_F(YosysDspTest, AllModulesAreDefined) {
  // one module per file.
  for (std::string_view name :
       {"boxcar", "delayw", "dspswitch", "fastfir", "fastfir_dynamictaps", "fastfir_fixedtaps", "firtap", "genericfir",
        "iiravg", "lfsr", "lfsr_fib", "lfsr_gal", "shalfband", "slowfil", "slowfil_fixedtaps", "slowfil_srl",
        "slowfil_srl_fixedtaps", "slowsymf", "smplfir"}) {
    EXPECT_NE(getModule(name), nullptr) << "module '" << name << "' not found";
  }
}

TEST_F(YosysDspTest, SmplfirOValIsANet) {
  // smplfir.v line 52: output wire [(OW-1):0] o_val; with parameter OW = IW+1 = 16.
  const hldb::Module *const module = getModule("smplfir");
  ASSERT_NE(module, nullptr) << "module 'smplfir' not found";
  {
    const hldb::Net *const net = hldb::findByName<hldb::Net>("o_val", module->getNets());
    ASSERT_NE(net, nullptr) << "net 'o_val' not found";
    EXPECT_EQ(hldb::getBitWidth(net).value_or(0), 16u) << "o_val";
    EXPECT_EQ(hldb::findByName<hldb::Variable>("o_val", module->getVariables()), nullptr)
        << "o_val is a net, not a variable";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
