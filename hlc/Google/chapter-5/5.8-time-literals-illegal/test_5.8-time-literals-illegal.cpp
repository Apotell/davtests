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

// Time literals (IEEE 1800-2023 Sec 5.8): "Time is written in integer or
// fixed-point format, followed without a space by a time unit (fs ps ns us ms
// s)."
//
// SV source:
//   23:   initial t = 2 ns;
//
// Checked:
//   - line 23 is a syntax error.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class TimeLiteralsIllegal : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.8-time-literals-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(TimeLiteralsIllegal, SpaceBeforeUnitIsSyntaxError) {
  EXPECT_NE(findEvent(EventType::ParseError, 23), nullptr)
      << "Sec 5.8: '2 ns' (a space before the time unit) must be a syntax error";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
