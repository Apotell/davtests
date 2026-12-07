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
// IEEE 1800-2023 Sec 23.2.2.3: a later ANSI port written with a data type but no direction inherits
// IEEE 1800-2023 Sec 6.21: "an explicit static keyword shall be required when an initialization value
// is specified as part of a static variable's declaration" in a static task, function or procedural
// block. top_illegal (the section's own example): svar2 (line 38) and loop3 (40) in an initial block,
// and y (45) in the static function fs. top_legal: svar1 is outside procedural code, loop3 and loop2
// carry a lifetime keyword, and x is in an automatic function, so none of them is reported; their
// lifetimes are checked in the model instead.
// Arguments: missing_lifetime_keyword.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class MissingLifetimeKeywordTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "missing_lifetime_keyword.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MissingLifetimeKeywordTest, InitializedStaticInInitialBlock) {
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, "svar2", 38, 9), nullptr);
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, "loop3", 40, 11), nullptr);
}

TEST_F(MissingLifetimeKeywordTest, InitializedStaticInStaticFunction) {
  EXPECT_NE(findEvent(EventType::CompMissingLifetimeKeyword, "y", 45, 9), nullptr);
}

TEST_F(MissingLifetimeKeywordTest, ModuleVariableIsStatic) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("top_legal", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const svar1 = hldb::findByName<hldb::Variable>("svar1", m->getVariables());
  ASSERT_NE(svar1, nullptr);
  EXPECT_FALSE(svar1->getAutomatic());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}