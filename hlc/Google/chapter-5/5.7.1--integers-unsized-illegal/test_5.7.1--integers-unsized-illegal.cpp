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

// An unsized number without a base (IEEE 1800-2023 Sec 5.7.1, Syntax 5-2):
//   unsigned_number ::= decimal_digit { _ | decimal_digit }
// A hexadecimal value needs the 'h base specifier. "4af" is neither a number
// nor a time literal ("af" is no time unit, Sec 5.8) nor an identifier (it
// starts with a digit), so it is a syntax error.
//
// SV source:
//   20:     a = 4af;
//
// Checked:
//   - the literal is a syntax error.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class IntegersUnsizedIllegal : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.7.1--integers-unsized-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IntegersUnsizedIllegal, HexDigitsWithoutBaseIsSyntaxError) {
  EXPECT_NE(findEvent(EventType::ParseError, 20), nullptr)
      << "Sec 5.7.1: '4af' has no base specifier and is not a legal number, so it must be a syntax error";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
