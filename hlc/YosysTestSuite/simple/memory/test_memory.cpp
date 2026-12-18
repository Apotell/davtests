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
// Arguments: memory.hlc
// Source: tests/YosysTestSuite/simple/memory.v
//
// CompIllegalPortRedeclaration: an ANSI port declaration describes the port completely; the port identifier
// shall not be redeclared, in part or in full, inside the module body (Sec 23.2.2.2).
// CompDuplicateDeclaration: within a name space it shall be illegal to declare a name twice (Sec 3.13).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class MemoryTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "memory.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MemoryTest, ReportsCompIllegalPortRedeclaration) {
  // line 141: (* gentb_constant=0 *) wire rst;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("rst"), 141, 33), nullptr)
      << "rst at line 141";
  // line 160: (* gentb_constant=0 *) wire rst;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("rst"), 160, 33), nullptr)
      << "rst at line 160";
}

TEST_F(MemoryTest, ReportsCompDuplicateDeclaration) {
  // line 141: (* gentb_constant=0 *) wire rst;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("rst"), 141, 33), nullptr)
      << "rst at line 141";
  // line 160: (* gentb_constant=0 *) wire rst;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("rst"), 160, 33), nullptr)
      << "rst at line 160";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
