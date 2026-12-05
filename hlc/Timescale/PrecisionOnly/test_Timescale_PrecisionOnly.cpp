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

// Test for tests/Timescale/precision_only.sv, compiled with
// -timescale=1ns/1ps (PrecisionOnly.hlc).
//
// m_prec_only declares "timeprecision 1fs;" and no timeunit (IEEE 1800-2023
// Sec 3.14.2.2). "If a timeunit is not specified within a module, program,
// package, or interface definition, then the time unit shall be determined
// using the following rules of precedence" (Sec 3.14.2.3): it is not nested,
// and the file has no `timescale and no compilation-unit timeunit, so "d)
// Else, the default time unit shall be used" gives 1ns. 1fs is at least as
// precise as 1ns (Sec 3.14).
//
// Time units and precisions are written as in Table 20-2 (Sec 20.4.1): the
// power of ten in seconds, so 1 ns is -9 and 1 fs is -15. The default time
// unit and precision are "implementation-specific" (Sec 3.14.2.3); HLC takes
// them from -timescale. m_prec_only is the only design element, so the
// compilation does not mix elements with and without time information (Sec
// 3.14.2.3: "It shall be an error if some design elements have a time unit
// and precision specified and others do not").

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

#include <gtest/gtest.h>

namespace hlc {

class TimescalePrecisionOnlyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PrecisionOnly.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TimescalePrecisionOnlyTest, DefaultUnitOwnPrecision) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m_prec_only", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'm_prec_only' not found";
  EXPECT_EQ(module->getTimeUnit(), -9) << "3.14.2.3 d: 1ns from -timescale";
  EXPECT_EQ(module->getTimePrecision(), -15) << "3.14.2.2: own timeprecision 1fs";
}

TEST_F(TimescalePrecisionOnlyTest, ReportsUsingGlobalTimescale) {
  EXPECT_NE(findEvent(EventType::CmdUsingGlobalTimescale, "1ns/1ps"), nullptr)
      << "the -timescale default gives the unit";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
