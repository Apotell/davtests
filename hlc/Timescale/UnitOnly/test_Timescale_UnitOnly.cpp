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

// Test for tests/Timescale/unit_only.sv, compiled with
// -timescale=1ns/1ps (UnitOnly.hlc).
//
// m_unit_only declares "timeunit 10ns;" and no timeprecision (IEEE 1800-2023
// Sec 3.14.2.2). Its precision follows the Sec 3.14.2.3 precedence: "If a
// timeprecision is not specified in the current time scope, then the time
// precision shall be determined following the same precedence as with time
// units". It is not nested, and the file has no `timescale and no
// compilation-unit timeprecision, so "d) Else, the default time unit shall be
// used" gives 1ps. Its own unit does not affect its precision.
//
// m_unit_inner is nested in m_unit_only and declares nothing: "a) If the
// module or interface definition is nested, then the time unit shall be
// inherited from the enclosing module or interface", and the precision
// follows the same precedence.
//
// Time units and precisions are written as in Table 20-2 (Sec 20.4.1): the
// power of ten in seconds, so 10 ns is -8 and 1 ps is -12. The default time
// unit and precision are "implementation-specific" (Sec 3.14.2.3); HLC takes
// them from -timescale. Both design elements get their time information the
// same way, so the compilation does not mix elements with and without it
// (Sec 3.14.2.3: "It shall be an error if some design elements have a time
// unit and precision specified and others do not").

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>

#include <gtest/gtest.h>

namespace hlc {

class TimescaleUnitOnlyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitOnly.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TimescaleUnitOnlyTest, OwnUnitDefaultPrecision) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m_unit_only", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "module 'm_unit_only' not found";
  EXPECT_EQ(module->getTimeUnit(), -8) << "3.14.2.2: own timeunit 10ns";
  EXPECT_EQ(module->getTimePrecision(), -12) << "3.14.2.3 d: 1ps from -timescale";
}

TEST_F(TimescaleUnitOnlyTest, NestedModuleInheritsUnitAndPrecision) {
  const hldb::Module *const outer = hldb::findByDefName<hldb::Module>("m_unit_only", m_design->getAllModules());
  ASSERT_NE(outer, nullptr) << "module 'm_unit_only' not found";
  const hldb::Module *const inner = hldb::findByDefName<hldb::Module>("m_unit_inner", outer->getModules());
  ASSERT_NE(inner, nullptr) << "module 'm_unit_inner' not found in m_unit_only";
  EXPECT_EQ(inner->getTimeUnit(), -8) << "3.14.2.3 a: inherited from m_unit_only";
  EXPECT_EQ(inner->getTimePrecision(), -12) << "3.14.2.3 a: inherited from m_unit_only";
}

TEST_F(TimescaleUnitOnlyTest, ReportsUsingGlobalTimescale) {
  EXPECT_NE(findEvent(EventType::CmdUsingGlobalTimescale, "1ns/1ps"), nullptr)
      << "the -timescale default gives the precision";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
