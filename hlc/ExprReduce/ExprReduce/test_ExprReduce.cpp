/*
 Copyright 2026 Apotell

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

// Expression reduction with hldb::ExprEval, over the compiled model of tests/ExprReduce/dut.sv: every
// parameter of module M1 (param = int'(2) + int'(3)) reduces, with no object provider, to a constant
// whose 64-bit integer value is 5.

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>

#include <cstdint>

namespace hlc {

class ExprReduceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ExprReduce.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ExprReduceTest, ReduceExpression) {
  ASSERT_NE(m_design, nullptr);
  const hldb::Module *const m1 = hldb::findByDefName<hldb::Module>("M1", m_design->getAllModules());
  ASSERT_NE(m1, nullptr) << "module 'M1' not found";
  ASSERT_NE(m1->getParameters(), nullptr);
  ASSERT_NE(hldb::findByName<hldb::Parameter>("param", m1->getParameters()), nullptr);

  for (const hldb::Any *p : *m1->getParameters()) {
    const hldb::Parameter *const parameter = any_cast<hldb::Parameter>(p);
    ASSERT_NE(parameter, nullptr);
    hldb::ExprEval eval(nullptr);
    hldb::Expr *reduced = nullptr;
    EXPECT_TRUE(eval.reduceExpr(parameter->getExpr(), parameter, &reduced, true));

    int64_t val = 0;
    const bool succeeded = eval.getInt64(reduced, &val);
    EXPECT_EQ(val, 5);
    EXPECT_TRUE(succeeded);
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
