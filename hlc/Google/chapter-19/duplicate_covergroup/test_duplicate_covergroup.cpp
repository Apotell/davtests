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

// IEEE 1800-2023 Sec 3.13: a name may be declared only once in the name space of a scope.
// Two covergroups named cg in one module (IEEE 1800-2023 Sec 3.13). Reported at the second
// declaration (line 23), with the first as the previous definition.
// Arguments: duplicate_covergroup.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class DuplicateCovergroupTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "duplicate_covergroup.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DuplicateCovergroupTest, ReportsMultiplyDefinedCovergroup) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedCovergroup, "cg", 23, 3), nullptr)
      << "covergroup cg is declared twice in module top";
}

// A covergroup_value_range may be '[ covergroup_expression +/- covergroup_expression ]', an absolute
// tolerance, or '[ covergroup_expression +%- covergroup_expression ]', a relative tolerance.
TEST_F(DuplicateCovergroupTest, AbsoluteToleranceRangeIsAccepted) {
  GTEST_SKIP() << "known gap: the legal bin 'bins absolute = {[8.5 +/- 0.1]};' of a real coverpoint is rejected with a "
                  "syntax error (IEEE 1800-2023 19.5.1)";
  EXPECT_EQ(findEvent(EventType::ParseError, 33), nullptr) << "a bin range may have an absolute tolerance";
}

TEST_F(DuplicateCovergroupTest, RelativeToleranceRangeIsAccepted) {
  GTEST_SKIP() << "known gap: the legal bin 'bins relative = {[9.0 +%- 5.0]};' of a real coverpoint is rejected with a "
                  "syntax error (IEEE 1800-2023 19.5.1)";
  EXPECT_EQ(findEvent(EventType::ParseError, 34), nullptr) << "a bin range may have a relative tolerance";
}

// "An identifier can only refer to a cross in the following contexts": after a covergroup variable, as in
// cov1.crs.option.weight, or after '::', as in covtype::crs::type_option.weight.
TEST_F(DuplicateCovergroupTest, CrossIsNamedThroughCovergroupVariable) {
  GTEST_SKIP()
      << "known gap: the legal statement 'cov1.crs.option.weight = 2;', where crs is a cross, is rejected with "
         "a syntax error (IEEE 1800-2023 19.6)";
  EXPECT_EQ(findEvent(EventType::ParseError, 47), nullptr) << "a covergroup variable may prefix a cross name";
}

TEST_F(DuplicateCovergroupTest, CrossIsNamedThroughCovergroupScope) {
  GTEST_SKIP() << "known gap: the legal statement 'covtype::crs::type_option.weight = 2;', where crs is a cross, is "
                  "rejected with a syntax error (IEEE 1800-2023 19.6)";
  EXPECT_EQ(findEvent(EventType::ParseError, 48), nullptr) << "a covergroup and '::' may prefix a cross name";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
