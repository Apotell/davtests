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
// Arguments: ClassExtendParam.hlc
// Source: tests/ClassExtendParam/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassExtendParamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassExtendParam.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassExtendParamTest, ReportsUnsupportedTypespec) {
  // line 7: class uvm_reg_sequence #(type BASE=uvm_sequence #(uvm_reg_item)) extends BASE;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_reg_item"), 7, 51), nullptr)
      << "uvm_reg_item at line 7";
}

TEST_F(ClassExtendParamTest, DoesNotReportCompIllegalNonstaticAccess) {
  GTEST_SKIP() << "Known HLC defect, misleading: m_sequencer is declared nowhere (the base class uvm_sequence_base is "
                  "undefined), so \"illegal access to non-static member\" names the wrong problem";
  // line 10: uvm_report_warning (m_sequencer.get_full_name());
  EXPECT_EQ(findEvent(EventType::CompIllegalNonstaticAccess, std::string_view("m_sequencer"), 10, 24), nullptr)
      << "m_sequencer at line 10";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
