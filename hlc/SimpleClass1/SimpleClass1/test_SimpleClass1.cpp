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

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class SimpleClass1Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SimpleClass1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// Class c2 is declared on line 96 and again on line 131 in the same scope; a name shall be
// declared once in a scope (IEEE 1800-2023 3.13).
TEST_F(SimpleClass1Test, ClassDefinedTwiceIsReported) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedClass, "c2", 131, 1), nullptr);
}

// top.v declares 'package uvm_pkg' although uvm_pkg is already compiled; a package name shall be
// declared once (IEEE 1800-2023 3.13).
TEST_F(SimpleClass1Test, PackageDefinedTwiceIsReported) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedPackage, "uvm_pkg"), nullptr);
}

// bits_t, uint64 and T name no type, and m_delay is declared neither in c2 nor in its base c3
// (IEEE 1800-2023 6.18, 8.13).
TEST_F(SimpleClass1Test, UndefinedNamesAreReported) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "bits_t", 100, 36), nullptr);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "uint64", 101, 38), nullptr);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "T", 102, 5), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "m_delay", 103, 5), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedSystemFunction, "foo", 144, 3), nullptr);
}

// "Calling a nonvoid function as if it has no return value shall be legal, but shall issue a
// warning" (IEEE 1800-2023 13.4.1): get_current_item returns int and foo has an implicit 1-bit type.
TEST_F(SimpleClass1Test, DiscardedReturnValuesAreReported) {
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, "get_current_item", 110, 3), nullptr);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, "foo", 112, 3), nullptr);
  EXPECT_NE(findEvent(EventType::CompUnusedReturnValue, "get_current_item", 113, 3), nullptr);
}

TEST_F(SimpleClass1Test, ReportsCompMultiplyDefinedDesignUnit) {
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedDesignUnit, std::string_view("uvm_pkg")), nullptr)
      << "uvm_pkg, reported without a position";
}

TEST_F(SimpleClass1Test, ReportsCompUsedBeforeDeclared) {
  EXPECT_NE(findEvent(EventType::CompUsedBeforeDeclared, std::string_view("c1"), 83, 3), nullptr) << "c1 at top.v:83";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
