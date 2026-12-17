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
// Arguments: UnitDefParam.hlc
// Source: tests/UnitDefParam/top.v
// Source: tests/UnitDefParam/small.v
//
// UnsupportedTypespec: the named type, module, interface or class is declared nowhere in the compiled
// sources, so the declaration or instance that uses it cannot be resolved.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class UnitDefParamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "UnitDefParam.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UnitDefParamTest, ReportsUnsupportedTypespec) {
  // top.v:26: M1 N1();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M1"), 26, 1), nullptr) << "M1 at top.v:26";
  // top.v:32: M2 N2();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M2"), 32, 1), nullptr) << "M2 at top.v:32";
  // top.v:39: M3 N3(); // instantiates
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M3"), 39, 1), nullptr) << "M3 at top.v:39";
  // top.v:52: M4 N4();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M4"), 52, 1), nullptr) << "M4 at top.v:52";
  // small.v:7: M1 N1();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("M1"), 7, 3), nullptr) << "M1 at small.v:7";
  // small.v:23: NO_DEF U5();
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("NO_DEF"), 23, 3), nullptr)
      << "NO_DEF at small.v:23";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
