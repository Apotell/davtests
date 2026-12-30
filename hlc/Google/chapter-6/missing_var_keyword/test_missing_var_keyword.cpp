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

// IEEE 1800-2023 Sec 6.23: "when [a type reference] is used in a variable declaration, it shall be
// preceded by the var keyword". var type(a) c, wire type(a) d and var type(a) f are legal.
// Arguments: missing_var_keyword.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

namespace hlc {

class MissingVarKeywordTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "missing_var_keyword.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(MissingVarKeywordTest, ReportsModuleItem) {
  EXPECT_NE(findEvent(EventType::MissingVarKeyword, "b", 21, 3), nullptr) << "type(a) b without var";
}

TEST_F(MissingVarKeywordTest, ReportsBlockItem) {
  EXPECT_NE(findEvent(EventType::MissingVarKeyword, "e", 25, 5), nullptr) << "type(a) e without var";
}

// 6.23: the operand of a type operator shall not contain a hierarchical reference.
TEST_F(MissingVarKeywordTest, HierarchicalReferenceInTypeOperatorIsReported) {
  EXPECT_NE(findEvent(EventType::IllegalHierReference, "u.v", 43, 12), nullptr) << "type(u.v)";
}

// 6.23: the operand of a type operator shall not refer to an element of a dynamic object.
TEST_F(MissingVarKeywordTest, DynamicElementInTypeOperatorIsReported) {
  EXPECT_NE(findEvent(EventType::IllegalDynamicElementReference, "dyn[0]", 44, 12), nullptr) << "dynamic array element";
  EXPECT_NE(findEvent(EventType::IllegalDynamicElementReference, "obj.f", 45, 12), nullptr) << "class member";
}

// 6.23: the expression of a type operator is not evaluated, so type(i++) only names the type of i++.
TEST_F(MissingVarKeywordTest, TypeOperatorOperandIsNotEvaluated) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("tref_top", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const f = hldb::findByName<hldb::Variable>("f", m->getVariables());
  ASSERT_NE(f, nullptr);
  EXPECT_EQ(f->getExpr(), nullptr) << "f has no initializer";
  const hldb::RefTypespec *const rt = f->getTypespec();
  ASSERT_NE(rt, nullptr);
  ASSERT_NE(rt->getPathElems(), nullptr);
  ASSERT_FALSE(rt->getPathElems()->empty());
  const hldb::Operation *const typeOp = any_cast<hldb::Operation>(rt->getPathElems()->at(0));
  ASSERT_NE(typeOp, nullptr);
  EXPECT_EQ(typeOp->getOpType(), vpiTypeOp);
  ASSERT_NE(typeOp->getOperands(), nullptr);
  ASSERT_EQ(typeOp->getOperands()->size(), 1u);
  const hldb::Operation *const inc = any_cast<hldb::Operation>(typeOp->getOperands()->at(0));
  ASSERT_NE(inc, nullptr);
  EXPECT_EQ(inc->getOpType(), vpiPostIncOp);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
