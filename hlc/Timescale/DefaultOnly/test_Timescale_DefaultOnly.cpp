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

// Test for tests/Timescale/default_only.sv, compiled with
// -timescale=1ns/1ps (DefaultOnly.hlc).
//
// No design element declares a timeunit or timeprecision, and the file has no
// `timescale and no compilation-unit timeunit, so IEEE 1800-2023 Sec 3.14.2.3
// gives every one of them the default:
//   "d) Else, the default time unit shall be used."
//   "If a timeprecision is not specified in the current time scope, then the
//   time precision shall be determined following the same precedence as with
//   time units."
// The rules apply to "a module, program, package, or interface definition",
// so each kind is checked. The nested m_inner takes both from m_outer ("a) If
// the module or interface definition is nested, then the time unit shall be
// inherited from the enclosing module or interface"), which has the default.
//
// Time units and precisions are written as in Table 20-2 (Sec 20.4.1): the
// power of ten in seconds, so 1 ns is -9 and 1 ps is -12. They are the
// vpiTimeUnit and vpiTimePrecision properties of the design element. The
// default time unit and precision are "implementation-specific" (Sec
// 3.14.2.3); HLC takes them from -timescale.
//
// Sec 3.14.2.3: "It shall be an error if some design elements have a time
// unit and precision specified and others do not." So this compilation has
// only design elements without time information; UnitOnly, PrecisionOnly and
// SourceOnly check the other rules in separate compilations.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/program.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class TimescaleDefaultOnlyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "DefaultOnly.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(TimescaleDefaultOnlyTest, ModuleTakesTheDefault) {
  const hldb::Module *const module = getModule("m_none");
  ASSERT_NE(module, nullptr) << "module 'm_none' not found";
  EXPECT_EQ(module->getTimeUnit(), -9) << "3.14.2.3 d: 1ns from -timescale";
  EXPECT_EQ(module->getTimePrecision(), -12) << "3.14.2.3 d: 1ps from -timescale";
}

TEST_F(TimescaleDefaultOnlyTest, NestedModuleInheritsTheDefault) {
  const hldb::Module *const outer = getModule("m_outer");
  ASSERT_NE(outer, nullptr) << "module 'm_outer' not found";
  EXPECT_EQ(outer->getTimeUnit(), -9) << "3.14.2.3 d";
  EXPECT_EQ(outer->getTimePrecision(), -12) << "3.14.2.3 d";

  const hldb::Module *const inner = hldb::findByDefName<hldb::Module>("m_inner", outer->getModules());
  ASSERT_NE(inner, nullptr) << "module 'm_inner' not found in m_outer";
  EXPECT_EQ(inner->getTimeUnit(), -9) << "3.14.2.3 a: inherited from m_outer";
  EXPECT_EQ(inner->getTimePrecision(), -12) << "3.14.2.3 a: inherited from m_outer";
}

TEST_F(TimescaleDefaultOnlyTest, PackageTakesTheDefault) {
  const hldb::Package *const package = hldb::findByDefName<hldb::Package>("p_none", m_design->getAllPackages());
  ASSERT_NE(package, nullptr) << "package 'p_none' not found";
  EXPECT_EQ(package->getTimeUnit(), -9) << "3.14.2.3 d";
  EXPECT_EQ(package->getTimePrecision(), -12) << "3.14.2.3 d";
}

TEST_F(TimescaleDefaultOnlyTest, InterfaceTakesTheDefault) {
  const hldb::Interface *const iface = hldb::findByDefName<hldb::Interface>("i_none", m_design->getAllInterfaces());
  ASSERT_NE(iface, nullptr) << "interface 'i_none' not found";
  EXPECT_EQ(iface->getTimeUnit(), -9) << "3.14.2.3 d";
  EXPECT_EQ(iface->getTimePrecision(), -12) << "3.14.2.3 d";
}

TEST_F(TimescaleDefaultOnlyTest, ProgramTakesTheDefault) {
  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("pr_none", m_design->getAllPrograms());
  ASSERT_NE(program, nullptr) << "program 'pr_none' not found";
  EXPECT_EQ(program->getTimeUnit(), -9) << "3.14.2.3 d";
  EXPECT_EQ(program->getTimePrecision(), -12) << "3.14.2.3 d";
}

TEST_F(TimescaleDefaultOnlyTest, ReportsUsingGlobalTimescale) {
  EXPECT_NE(findEvent(EventType::CmdUsingGlobalTimescale, "1ns/1ps"), nullptr) << "the -timescale default is used";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
