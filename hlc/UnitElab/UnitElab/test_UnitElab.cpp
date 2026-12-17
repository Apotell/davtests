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
// Arguments: UnitElab.hlc
// Source: tests/UnitElab/top.v
// Source: tests/UnitElab/small.v
//
// CompUndeclaredPort: each port named in a non-ANSI port list shall also be declared in the module body
// as input, output, inout, ref or an interface port (Sec 23.2.2.1).
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitElabTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitElab.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitElabTest, ReportsCompUndeclaredPort) {
  // top.v:35: module test(a, b);
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("a"), 35, 13), nullptr) << "a at top.v:35";
  EXPECT_NE(findEvent(EventType::CompUndeclaredPort, std::string_view("b"), 35, 16), nullptr) << "b at top.v:35";
}

TEST_F(UnitElabTest, ReportsUnsupportedTypespec) {
  // top.v:3: bottom3 u2 (a, b);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bottom3"), 3, 2), nullptr)
      << "bottom3 at top.v:3";
  // small.v:20: M1 N1();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M1"), 20, 1), nullptr) << "M1 at small.v:20";
  // small.v:26: M2 N2();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M2"), 26, 1), nullptr) << "M2 at small.v:26";
  // small.v:33: M3 N3(); // instantiates
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M3"), 33, 1), nullptr) << "M3 at small.v:33";
  // small.v:46: M4 N4();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M4"), 46, 1), nullptr) << "M4 at small.v:46";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
