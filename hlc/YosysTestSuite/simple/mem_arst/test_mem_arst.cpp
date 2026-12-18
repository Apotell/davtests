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
// Arguments: mem_arst.hlc
// Source: tests/YosysTestSuite/simple/mem_arst.v
//
// CompIllegalPortRedeclaration: an ANSI port declaration describes the port completely; the port identifier
// shall not be redeclared, in part or in full, inside the module body (Sec 23.2.2.2).
// CompDuplicateDeclaration: within a name space it shall be illegal to declare a name twice (Sec 3.13).
// IllegalWireLhs: a procedural assignment cannot target a net (Sec 10.4, Table 10-1).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class MemArstTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "mem_arst.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MemArstTest, ReportsCompIllegalPortRedeclaration) {
  // line 13: reg [DataWidth-1:0] Data_o;
  EXPECT_NE(findEvent(EventType::CompIllegalPortRedeclaration, std::string_view("Data_o"), 13, 23), nullptr)
      << "Data_o at line 13";
}

TEST_F(MemArstTest, ReportsCompDuplicateDeclaration) {
  // line 13: reg [DataWidth-1:0] Data_o;
  EXPECT_NE(findEvent(EventType::CompDuplicateDeclaration, std::string_view("Data_o"), 13, 23), nullptr)
      << "Data_o at line 13";
}

TEST_F(MemArstTest, ReportsIllegalWireLhs) {
  // line 26: Data_o <= 'bx;
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Data_o"), 26, 7), nullptr) << "Data_o at line 26";
  // line 34: Data_o <= Mem[Addr_i];
  EXPECT_NE(findEvent(EventType::IllegalWireLhs, std::string_view("Data_o"), 34, 7), nullptr) << "Data_o at line 34";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
