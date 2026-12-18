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
// Arguments: syntax_err12.hlc
// Source: tests/YosysTestSuite/errors/syntax_err12.v
//
// CompIllegalPortInitializer: only an input port can have a default value and only an output variable
// port can be initialized; an interface port can have neither (Sec 23.2.2.4).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class SyntaxErr12Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "syntax_err12.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SyntaxErr12Test, ReportsCompIllegalPortInitializer) {
  // line 5: iface x = 1'b0
  EXPECT_NE(findEvent(EventType::CompIllegalPortInitializer, std::string_view("x"), 5, 13), nullptr) << "x at line 5";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
