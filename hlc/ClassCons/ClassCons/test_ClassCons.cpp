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
// Arguments: ClassCons.hlc
// Source: tests/ClassCons/top.sv
//
// CompProgramObsoleteUsage: HLC warns on every program declaration (Clause 24). This is advisory: the
// standard does not deprecate programs.
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassConsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ClassCons.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassConsTest, ReportsCompProgramObsoleteUsage) {
  // line 9: program class_t;
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("class_t"), 9, 9), nullptr)
      << "class_t at line 9";
}

TEST_F(ClassConsTest, ReportsUnsupportedTypespec) {
  // line 55: D_PKG_UNDEF f;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("D_PKG_UNDEF"), 55, 4), nullptr)
      << "D_PKG_UNDEF at line 55";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
