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
// Arguments: ClassMemberFunc.hlc
// Source: tests/ClassMemberFunc/dut.sv
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedClass: an out-of-block method declaration names a class that is not declared
// (Sec 8.24).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberFuncTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassMemberFunc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassMemberFuncTest, ReportsUnsupportedTypespec) {
  // line 15: uvm_resource_base rsrc = rq.get(i);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_resource_base"), 15, 3), nullptr)
      << "uvm_resource_base at line 15";
}

TEST_F(ClassMemberFuncTest, ReportsCompUndefinedClass) {
  // line 12: function void uvm_sequencer_base::start_phase_sequence();
  EXPECT_NE(findEvent(EventType::CompUndefinedClass, std::string_view("uvm_sequencer_base"), 12, 15), nullptr)
      << "uvm_sequencer_base at line 12";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
