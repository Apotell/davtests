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

// Tests for 9.3.5--label-before-end.sv: 9.3.5: "A label cannot appear before the end, join,
// join_any, or join_none, as these keywords do not form a statement." In the grammar a label is
// followed by a statement item (statement ::= [ block_identifier : ] { attribute_instance }
// statement_item), so both labels are syntax errors.
//
// Checked: a syntax error is reported at the end keyword and at the join keyword.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class LabelBeforeEndTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9.3.5--label-before-end.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(LabelBeforeEndTest, LabelBeforeEnd) {
  // lx: end
  EXPECT_NE(findEvent(EventType::ParseError, 28, 8), nullptr);
}

TEST_F(LabelBeforeEndTest, LabelBeforeJoin) {
  // ly: join
  EXPECT_NE(findEvent(EventType::ParseError, 31, 6), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
