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

// Test for tests/Timescale/unit_scope.sv and source_timescale.sv,
// compiled with -timescale=1ns/1ps and -fileunit (SourceOnly.hlc).
//
// Every design element gets its time unit and precision from the source, so
// the -timescale default is not used for any of them. With -fileunit each file
// is its own compilation unit (IEEE 1800-2023 Sec 3.12.1 b), and "The
// `timescale directive only affects the current compilation unit; it does not
// span multiple compilation units" (Sec 3.14.2.1).
//
// unit_scope.sv: "timeunit 100ps; timeprecision 10fs;" outside every
//   declaration, then s_cu with no time information: "c) Else, if the
//   compilation-unit scope specifies a time unit (outside all other
//   declarations), then the time unit shall be set to the time units of the
//   compilation unit" (Sec 3.14.2.3), and the precision follows the same
//   precedence.
//
// source_timescale.sv: "`timescale 1us/1ns", then s_ts, s_pkg, s_if and s_prog
//   with no time information: "b) Else, if a `timescale directive has been
//   previously specified (within the compilation unit), then the time unit
//   shall be set to the units of the last `timescale directive". s_own
//   declares its own timeunit and timeprecision, which the `timescale does not
//   replace: it applies to "all design elements that follow this directive and
//   that do not have timeunit and timeprecision constructs specified within the
//   design element" (Sec 3.14.2.1).
//
// Time units and precisions are written as in Table 20-2 (Sec 20.4.1): the
// power of ten in seconds, so 1 us is -6, 100 ps is -10 and 10 fs is -14.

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

class TimescaleSourceOnlyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SourceOnly.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(TimescaleSourceOnlyTest, CompilationUnitTimeunitBeatsDefault) {
  const hldb::Module *const module = getModule("s_cu");
  ASSERT_NE(module, nullptr) << "module 's_cu' not found";
  EXPECT_EQ(module->getTimeUnit(), -10) << "3.14.2.3 c: compilation-unit timeunit 100ps";
  EXPECT_EQ(module->getTimePrecision(), -14) << "3.14.2.3 c: compilation-unit timeprecision 10fs";
}

TEST_F(TimescaleSourceOnlyTest, TimescaleBeatsDefault) {
  const hldb::Module *const module = getModule("s_ts");
  ASSERT_NE(module, nullptr) << "module 's_ts' not found";
  EXPECT_EQ(module->getTimeUnit(), -6) << "3.14.2.3 b: `timescale 1us/1ns";
  EXPECT_EQ(module->getTimePrecision(), -9) << "3.14.2.3 b: `timescale 1us/1ns";
}

TEST_F(TimescaleSourceOnlyTest, OwnDeclarationsBeatTimescale) {
  const hldb::Module *const module = getModule("s_own");
  ASSERT_NE(module, nullptr) << "module 's_own' not found";
  EXPECT_EQ(module->getTimeUnit(), -10) << "3.14.2.2: own timeunit 100ps";
  EXPECT_EQ(module->getTimePrecision(), -14) << "3.14.2.2: own timeprecision 10fs";
}

TEST_F(TimescaleSourceOnlyTest, PackageTakesTimescale) {
  const hldb::Package *const package = hldb::findByDefName<hldb::Package>("s_pkg", m_design->getAllPackages());
  ASSERT_NE(package, nullptr) << "package 's_pkg' not found";
  EXPECT_EQ(package->getTimeUnit(), -6) << "3.14.2.3 b";
  EXPECT_EQ(package->getTimePrecision(), -9) << "3.14.2.3 b";
}

TEST_F(TimescaleSourceOnlyTest, InterfaceTakesTimescale) {
  const hldb::Interface *const iface = hldb::findByDefName<hldb::Interface>("s_if", m_design->getAllInterfaces());
  ASSERT_NE(iface, nullptr) << "interface 's_if' not found";
  EXPECT_EQ(iface->getTimeUnit(), -6) << "3.14.2.3 b";
  EXPECT_EQ(iface->getTimePrecision(), -9) << "3.14.2.3 b";
}

TEST_F(TimescaleSourceOnlyTest, ProgramTakesTimescale) {
  const hldb::Program *const program = hldb::findByDefName<hldb::Program>("s_prog", m_design->getAllPrograms());
  ASSERT_NE(program, nullptr) << "program 's_prog' not found";
  EXPECT_EQ(program->getTimeUnit(), -6) << "3.14.2.3 b";
  EXPECT_EQ(program->getTimePrecision(), -9) << "3.14.2.3 b";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
