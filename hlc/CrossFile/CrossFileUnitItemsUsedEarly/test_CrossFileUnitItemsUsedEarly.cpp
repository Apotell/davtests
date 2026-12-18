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

// IEEE 1800-2023 Sec 3.12.1: "Other than for task and function names (see 23.8.1), references shall only
// be made to names already defined in the compilation unit. The use of an explicit $unit:: prefix only
// provides for name disambiguation and does not add the ability to refer to later compilation-unit
// items." Without -fileunit both files form one compilation unit in the order they are compiled;
// use_late_items.sv is compiled first, so what late_items.sv declares comes after its uses.
// Sources: tests/CrossFile/use_late_items.sv, tests/CrossFile/late_items.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class CrossFileUnitItemsUsedEarlyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CrossFileUnitItemsUsedEarly.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CrossFileUnitItemsUsedEarlyTest, TypedefOfLaterFile) {
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, "nibble_t", 22), nullptr)
      << "3.12.1: nibble_t is declared in a file compiled later";
}

TEST_F(CrossFileUnitItemsUsedEarlyTest, VariableOfLaterFile) {
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, "late_b", 24), nullptr)
      << "3.12.1: late_b is declared in a file compiled later";
}

TEST_F(CrossFileUnitItemsUsedEarlyTest, VariableLaterInFile) {
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, "b", 29), nullptr) << "3.12.1: b is defined later";
}

TEST_F(CrossFileUnitItemsUsedEarlyTest, UnitPrefixDoesNotReachLaterItems) {
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, "b", 30), nullptr)
      << "3.12.1: $unit adds no special forward referencing";
}

TEST_F(CrossFileUnitItemsUsedEarlyTest, ReportsCompForwardReferenceInCompilationUnit) {
  EXPECT_NE(findEvent(EventType::CompForwardReferenceInCompilationUnit, std::string_view("b"), 29, 11), nullptr)
      << "b at use_late_items.sv:29";
  EXPECT_NE(findEvent(EventType::CompForwardReferenceInCompilationUnit, std::string_view("b"), 30, 18), nullptr)
      << "b at use_late_items.sv:30";
  EXPECT_NE(findEvent(EventType::CompForwardReferenceInCompilationUnit, std::string_view("late_b"), 24, 14), nullptr)
      << "late_b at use_late_items.sv:24";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
