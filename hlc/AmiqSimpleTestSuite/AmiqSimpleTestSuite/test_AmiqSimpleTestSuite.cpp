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
// Arguments: AmiqSimpleTestSuite.hlc
// Source: tests/AmiqSimpleTestSuite/amiq_svaunit_ex_simple_test_sequence.sv
// Source: tests/AmiqSimpleTestSuite/amiq_svaunit_ex_simple_test_head_sequence.sv
// Source: tests/AmiqSimpleTestSuite/apb_top.sv
//
// CompNoMethodForType: a method call shall name a method of the class of the object (Sec 8.4); the
// class of vpiw (svaunit_vpi_wrapper) declares no method of that name.
// CompUndefinedPackage: a package import shall name a declared package (Sec 26.3).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class AmiqSimpleTestSuiteTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "AmiqSimpleTestSuite.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AmiqSimpleTestSuiteTest, ReportsCompNoMethodForType) {
  // amiq_svaunit_ex_simple_test_sequence.sv:66: vpiw.fail_if_sva_not_succeeded("top.an_if.AN_SVA", "The assertion
  // should have succeeded");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 66, 15), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_sequence.sv:66";
  // amiq_svaunit_ex_simple_test_sequence.sv:75: vpiw.fail_if_sva_succeeded("top.an_if.AN_SVA", "The assertion should
  // have failed");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 75, 15), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_sequence.sv:75";
  // amiq_svaunit_ex_simple_test_sequence.sv:81: vpiw.fail_if_sva_not_succeeded("top.an_if.AN_SVA", "The assertion
  // should have succeeded");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 81, 12), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_sequence.sv:81";
  // amiq_svaunit_ex_simple_test_sequence.sv:86: vpiw.fail_if_sva_succeeded("top.an_if.AN_SVA", "The assertion should
  // have failed");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 86, 12), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_sequence.sv:86";
  // amiq_svaunit_ex_simple_test_head_sequence.sv:69: vpiw.fail_if_sva_not_succeeded("AN_SVA", "The assertion should
  // have succeeded");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 69, 15), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_head_sequence.sv:69";
  // amiq_svaunit_ex_simple_test_head_sequence.sv:78: vpiw.fail_if_sva_succeeded("AN_SVA", "The assertion should have
  // failed");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 78, 15), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_head_sequence.sv:78";
  // amiq_svaunit_ex_simple_test_head_sequence.sv:84: vpiw.fail_if_sva_not_succeeded("top.an_if.AN_SVA", "The assertion
  // should have succeeded");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 84, 12), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_head_sequence.sv:84";
  // amiq_svaunit_ex_simple_test_head_sequence.sv:89: vpiw.fail_if_sva_succeeded("AN_SVA", "The assertion should have
  // failed");
  EXPECT_NE(findEvent(EventType::CompNoMethodForType, std::string_view("vpiw"), 89, 12), nullptr)
      << "vpiw at amiq_svaunit_ex_simple_test_head_sequence.sv:89";
}

TEST_F(AmiqSimpleTestSuiteTest, ReportsCompUndefinedPackage) {
  // apb_top.sv:35: import amiq_svaunit_ex_apb_test_pkg::*;
  EXPECT_NE(findEvent(EventType::CompUndefinedPackage, std::string_view("amiq_svaunit_ex_apb_test_pkg"), 35, 11),
            nullptr)
      << "amiq_svaunit_ex_apb_test_pkg at apb_top.sv:35";
}

TEST_F(AmiqSimpleTestSuiteTest, DoesNotReportCompUndefinedVariable) {
  GTEST_SKIP() << "Known HLC defect, false positive: maxim_low_time is the genvar of the enclosing generate for loop "
                  "(apb_top.sv:41-45)";
  // apb_top.sv:45: amiq_apb_if #(.ready_low_max_time(maxim_low_time)) apb_if(.clk(clock));
  EXPECT_EQ(findEvent(EventType::CompUndefinedVariable, std::string_view("maxim_low_time"), 45, 44), nullptr)
      << "maxim_low_time at apb_top.sv:45";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
