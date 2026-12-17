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

// IEEE 1800-2023 Sec 37.52 detail 2: the operands of a property operation follow the BNF order,
// except that vpiNexttimeOp takes the property, then the count, the count given only when it is
// different from 1; and vpiAlwaysOp / vpiEventuallyOp take the property, then the left and the
// right range bound. Detail 3: vpiOpStrong is TRUE for the strong forms (s_nexttime, s_always,
// s_eventually).
//   N1: nexttime a              -> [a]
//   N2: nexttime [1] a          -> [a]          (count 1 left out)
//   N3: s_nexttime [2] a        -> [a, 2]       strong
//   A1: always [2:5] a          -> [a, 2, 5]
//   A2: always [1:$] a          -> [a, 1, $]    (Sec 16.12.11: unbounded range allowed for always)
//   A3: s_always [2:5] a        -> [a, 2, 5]    strong
//   E1: eventually [1:3] a      -> [a, 1, 3]
//   E2: s_eventually [1:$] a    -> [a, 1, $]    strong
// strong(s) / weak(s) (Sec 16.12.2) have no operator in Sec 37.52; HLDB models them with its own
// vpiStrongOp / vpiWeakOp (sv_vpi_user.h), whose single operand is the sequence. A vpiStrongOp
// operation also has vpiOpStrong set, as detail 3 marks a strong sequence expression.
//   S1: strong(a ##1 b)         -> vpiStrongOp [a ##1 b], strong
//   W1: weak(a ##1 b)           -> vpiWeakOp [a ##1 b]
// Arguments: property_operators.hlc

#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PropertyOperatorsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "property_operators.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Assertions are named by their label, which is not their vpiName.
  static const hldb::ConcurrentAssertions *findAssertion(std::string_view label) {
    const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
    if ((module == nullptr) || (module->getConcurrentAssertions() == nullptr)) return nullptr;
    for (const hldb::ConcurrentAssertions *assertion : *module->getConcurrentAssertions()) {
      if ((assertion != nullptr) && (assertion->getLabel() == label)) return assertion;
    }
    return nullptr;
  }

  // The operation the assertion's property consists of.
  static const hldb::Operation *getOperation(std::string_view label) {
    const hldb::ConcurrentAssertions *const assertion = findAssertion(label);
    if (assertion == nullptr) return nullptr;
    const hldb::PropertySpec *const spec = assertion->getProperty<hldb::PropertySpec>();
    if (spec == nullptr) return nullptr;
    return spec->getPropertyExpr<hldb::Operation>();
  }

  // Operand 0 is the property, the signal a.
  static void expectPropertyA(const hldb::AnyCollection *operands) {
    ASSERT_NE(operands, nullptr);
    ASSERT_FALSE(operands->empty());
    const hldb::RefObj *const property = any_cast<hldb::RefObj>(operands->at(0));
    ASSERT_NE(property, nullptr);
    EXPECT_EQ(property->getName(), std::string_view("a"));
  }

  static void expectConstant(const hldb::Any *operand, std::string_view text) {
    ASSERT_NE(operand, nullptr);
    ASSERT_EQ(operand->getAnyType(), hldb::AnyType::Constant) << text;
    const hldb::Constant *const constant = static_cast<const hldb::Constant *>(operand);
    EXPECT_EQ(constant->getDecompile(), std::string_view(text));
    if (text == std::string_view("$")) {
      EXPECT_EQ(constant->getConstType(), vpiUnboundedConst);
    }
  }

  // An operation on a with no bound: [a].
  static void expectUnbounded(std::string_view label, int32_t opType, bool strong) {
    const hldb::Operation *const operation = getOperation(label);
    ASSERT_NE(operation, nullptr) << label;
    EXPECT_EQ(operation->getOpType(), opType) << label;
    EXPECT_EQ(operation->getOpStrong(), strong) << label;
    expectPropertyA(operation->getOperands());
    EXPECT_EQ(operation->getOperands()->size(), 1u) << label;
  }

  // An operation on a with a count: [a, count].
  static void expectCount(std::string_view label, int32_t opType, bool strong, std::string_view count) {
    const hldb::Operation *const operation = getOperation(label);
    ASSERT_NE(operation, nullptr) << label;
    EXPECT_EQ(operation->getOpType(), opType) << label;
    EXPECT_EQ(operation->getOpStrong(), strong) << label;
    expectPropertyA(operation->getOperands());
    ASSERT_EQ(operation->getOperands()->size(), 2u) << label;
    expectConstant(operation->getOperands()->at(1), count);
  }

  // An operation on a with a range: [a, left, right].
  static void expectRange(std::string_view label, int32_t opType, bool strong, std::string_view left,
                          std::string_view right) {
    const hldb::Operation *const operation = getOperation(label);
    ASSERT_NE(operation, nullptr) << label;
    EXPECT_EQ(operation->getOpType(), opType) << label;
    EXPECT_EQ(operation->getOpStrong(), strong) << label;
    expectPropertyA(operation->getOperands());
    ASSERT_EQ(operation->getOperands()->size(), 3u) << label;
    expectConstant(operation->getOperands()->at(1), left);
    expectConstant(operation->getOperands()->at(2), right);
  }

  // strong(a ##1 b) / weak(a ##1 b): the sequence is the single operand.
  static void expectStrength(std::string_view label, int32_t opType, bool strong) {
    const hldb::Operation *const operation = getOperation(label);
    ASSERT_NE(operation, nullptr) << label;
    EXPECT_EQ(operation->getOpType(), opType) << label;
    EXPECT_EQ(operation->getOpStrong(), strong) << label;
    ASSERT_NE(operation->getOperands(), nullptr) << label;
    ASSERT_EQ(operation->getOperands()->size(), 1u) << label;
    const hldb::Operation *const sequence = any_cast<hldb::Operation>(operation->getOperands()->at(0));
    ASSERT_NE(sequence, nullptr) << label;
    EXPECT_EQ(sequence->getOpType(), vpiCycleDelayOp) << label;
  }
};

TEST_F(PropertyOperatorsTest, NexttimeWithoutCount) { expectUnbounded("N1", vpiNexttimeOp, false); }

TEST_F(PropertyOperatorsTest, NexttimeCountOfOneIsLeftOut) { expectUnbounded("N2", vpiNexttimeOp, false); }

TEST_F(PropertyOperatorsTest, StrongNexttimeCountFollowsProperty) { expectCount("N3", vpiNexttimeOp, true, "2"); }

TEST_F(PropertyOperatorsTest, AlwaysRangeBoundsFollowProperty) { expectRange("A1", vpiAlwaysOp, false, "2", "5"); }

TEST_F(PropertyOperatorsTest, AlwaysUnboundedRange) { expectRange("A2", vpiAlwaysOp, false, "1", "$"); }

TEST_F(PropertyOperatorsTest, StrongAlwaysRangeBoundsFollowProperty) { expectRange("A3", vpiAlwaysOp, true, "2", "5"); }

TEST_F(PropertyOperatorsTest, EventuallyRangeBoundsFollowProperty) {
  expectRange("E1", vpiEventuallyOp, false, "1", "3");
}

TEST_F(PropertyOperatorsTest, StrongEventuallyUnboundedRange) { expectRange("E2", vpiEventuallyOp, true, "1", "$"); }

TEST_F(PropertyOperatorsTest, StrongSequence) { expectStrength("S1", vpiStrongOp, true); }

TEST_F(PropertyOperatorsTest, WeakSequence) { expectStrength("W1", vpiWeakOp, false); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
