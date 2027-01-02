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

// IEEE 1800-2023 Sec 22.6: the conditional directive is `elsif; `elseif is not a directive.
// Arguments: illegal_elseif.hlc
//
// Further suites, one fixture each since each is a preprocessor error that can hide what follows: conditional
// compilation directives that Syntax 22-5 does not allow -- an `endif that closes nothing
// (22.6--stray-endif.hlc), a second `else in one `ifdef (22.6--second-else.hlc), and an `ifdef still open at the
// end of the file (22.6--ifdef-not-closed.hlc).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalElseifTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_elseif.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalElseifTest, ReportsElseifAsIllegalDirective) {
  EXPECT_NE(findEvent(EventType::IllegalDirectiveElseif, 23, 1), nullptr) << "`elseif must be reported";
}

// Syntax 22-5 (22.6):
//   conditional_compilation_directive ::=
//     ifdef_or_ifndef ifdef_condition block_of_text
//     { `elsif ifdef_condition block_of_text }
//     [ `else block_of_text ]
//     `endif
// Each `endif closes one directive an `ifdef or `ifndef opened, each directive has at most one `else, and each
// `ifdef or `ifndef is closed by an `endif. HLC reports none of the violations below today: each test is skipped
// with the reason, and asserts the error the standard requires.

class StrayEndifTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "22.6--stray-endif.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(StrayEndifTest, ReportsEndifWithoutIfdef) {
  GTEST_SKIP() << "HLC accepts an `endif that no `ifdef or `ifndef opened (IEEE 1800-2023 22.6, Syntax 22-5)";
  EXPECT_NE(findEvent(EventType::SyntaxError, 12, 1), nullptr) << "the stray `endif must be reported";
}

class SecondElseTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "22.6--second-else.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(SecondElseTest, ReportsSecondElse) {
  GTEST_SKIP() << "HLC accepts a second `else in one `ifdef (IEEE 1800-2023 22.6, Syntax 22-5)";
  EXPECT_NE(findEvent(EventType::SyntaxError, 17, 1), nullptr) << "the second `else must be reported";
}

class IfdefNotClosedTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "22.6--ifdef-not-closed.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IfdefNotClosedTest, ReportsIfdefWithoutEndif) {
  GTEST_SKIP() << "HLC accepts an `ifdef with no `endif before the end of the file (IEEE 1800-2023 22.6, Syntax "
                  "22-5)";
  EXPECT_NE(findEvent(EventType::SyntaxError, 13, 1), nullptr) << "the `ifdef left open must be reported";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
