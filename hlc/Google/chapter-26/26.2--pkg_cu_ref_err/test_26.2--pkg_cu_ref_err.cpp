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

// IEEE 1800-2023 Sec 26.2: "A package shall not refer to items defined in the compilation-unit
// scope." Line 27, "int x = g;", refers from package p to the compilation-unit variable g
// declared on line 24; line 28, "int z = $unit::g;", names it through $unit::, which only
// disambiguates (Sec 3.12.1). Package pf (lines 44-48) calls the compilation-unit function cu_f and
// task cu_t and uses the literal CU_A of a compilation-unit enum: items of that scope too. Package pi
// (lines 56-62) uses only what it declares or imports from package q, which is legal.
// Package pd (lines 66-68) calls cu_dpi, a DPI import declared in the compilation-unit scope.
// Source: tests/Google/chapter-26/26.2--pkg_cu_ref_err.sv

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class PkgCuRefErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_cu_ref_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PkgCuRefErrTest, ReportsErrorOnReferenceToCompilationUnitItem) {
  EXPECT_NE(findEvent(EventType::PackageRefersToUnitItem, "g", 27, 11), nullptr)
      << "26.2: package p shall not refer to the compilation-unit variable g";
  EXPECT_NE(findEvent(EventType::PackageRefersToUnitItem, "g", 28, 18), nullptr)
      << "26.2: $unit::g still refers to a compilation-unit item";
}

TEST_F(PkgCuRefErrTest, ReportsCallsAndEnumLiteralsOfTheCompilationUnit) {
  EXPECT_NE(findEvent(EventType::PackageRefersToUnitItem, "cu_f", 45, 11), nullptr)
      << "26.2: the compilation-unit function cu_f is an item of that scope";
  EXPECT_NE(findEvent(EventType::PackageRefersToUnitItem, "cu_t", 46, 13), nullptr)
      << "26.2: the compilation-unit task cu_t is an item of that scope";
  EXPECT_NE(findEvent(EventType::PackageRefersToUnitItem, "CU_A", 47, 11), nullptr)
      << "26.2: CU_A is a literal of an enum declared in the compilation-unit scope";
  EXPECT_NE(findEvent(EventType::PackageRefersToUnitItem, "cu_dpi", 67, 11), nullptr)
      << "26.2: the DPI import cu_dpi is declared in the compilation-unit scope";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
