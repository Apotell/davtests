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
// Arguments: UnitForeach.hlc
// Source: tests/UnitForeach/top.v
// Source: tests/UnitForeach/top2.v
//
// CompUnusedReturnValue: calling a nonvoid function as a statement is legal but shall issue a warning
// (Sec 13.4.1).
// CompIllegalWildcardIndexUse: an associative array with a wildcard index type shall not be used in a
// foreach loop (Sec 7.8.1).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.
// CompUndefinedClass: an out-of-block method declaration names a class that is not declared
// (Sec 8.24).
//
// mine is declared without a return type, so it returns an implicit 1-bit logic value (Sec 13.4) and
// calling it as a statement leaves that value unused (Sec 13.4.1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitForeachTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitForeach.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitForeachTest, ReportsCompUnusedReturnValue) {
  // top.v:58: m_submaps[submap].mine();
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("mine"), 58, 11), nullptr)
      << "mine at top.v:58";
  // top.v:64: m_submaps[i].mine();
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("mine"), 64, 11), nullptr)
      << "mine at top.v:64";
  // top.v:70: m_submaps3[i].mine();
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, std::string_view("mine"), 70, 10), nullptr)
      << "mine at top.v:70";
}

TEST_F(UnitForeachTest, ReportsCompIllegalWildcardIndexUse) {
  // top.v:61: foreach (m_submaps2[i]) begin
  EXPECT_NE(findEvent(EventType::CompIllegalWildcardIndexUse, std::string_view("m_submaps2"), 61, 6), nullptr)
      << "m_submaps2 at top.v:61";
}

TEST_F(UnitForeachTest, ReportsUnsupportedTypespec) {
  // top2.v:5: function void uvm_sequencer_base::do_print (uvm_printer printer);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("uvm_printer"), 5, 47), nullptr)
      << "uvm_printer at top2.v:5";
}

TEST_F(UnitForeachTest, ReportsCompUndefinedClass) {
  // top2.v:5: function void uvm_sequencer_base::do_print (uvm_printer printer);
  EXPECT_NE(findEvent(EventType::CompUndefinedClass, std::string_view("uvm_sequencer_base"), 5, 17), nullptr)
      << "uvm_sequencer_base at top2.v:5";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
