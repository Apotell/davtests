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
// Arguments: BitSelectHier.hlc
// Source: tests/BitSelectHier/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedVariable: every name used in an expression shall resolve to a declaration (IEEE 1800-2023
// Sec 23.9). An implicit net is only created for a port connection or for the plain identifier on the
// left-hand side of a continuous assignment (Sec 6.10), so each reference below is an error.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class BitSelectHierTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "BitSelectHier.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(BitSelectHierTest, ReportsUnsupportedTypespec) {
  // line 41: function uvm_mem_mam_cfg uvm_mem_mam::reconfigure(uvm_mem_mam_cfg cfg = null);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_mem_mam_cfg"), 41, 51), nullptr)
      << "uvm_mem_mam_cfg at line 41";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_mem_mam_cfg"), 41, 10), nullptr)
      << "uvm_mem_mam_cfg at line 41";
  // line 37: extern function uvm_mem_mam_cfg reconfigure(uvm_mem_mam_cfg cfg = null);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_mem_mam_cfg"), 37, 45), nullptr)
      << "uvm_mem_mam_cfg at line 37";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_mem_mam_cfg"), 37, 17), nullptr)
      << "uvm_mem_mam_cfg at line 37";
}

TEST_F(BitSelectHierTest, ReportsCompUndefinedVariable) {
  // line 43: top = this.in_use[i].get_start_offset();
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("top"), 43, 4), nullptr) << "top at line 43";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("i"), 43, 22), nullptr) << "i at line 43";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
