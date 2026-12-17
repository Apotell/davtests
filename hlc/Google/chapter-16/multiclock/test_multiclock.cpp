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

// IEEE 1800-2023 Sec 16.13.1: "Differently clocked or multiclocked sequence operands cannot be
// combined with any sequence operators other than ##1 and ##0." Illegal: s_delay2 (##2, line 21),
// s_intersect (22), s_within (23), s_range (##[1:3], 24) and the assertion A1 (27). Legal:
// s_concat1 and s_concat0 (the Sec 16.13.1 examples), s_same_clock (one clock), and p_and, whose and
// of differently clocked operands is a property conjunction (Sec 16.13.2).
//
// Sec 16.13.2, A.2.10: property_expr ::= ... | clocking_event property_expr, and
// sequence_expr ::= ... | clocking_event sequence_expr. So `@(e) X` is a clocked sequence (Sec 37.56,
// vpiClockingEvent + vpiSequenceExpr) only when X is a sequence expression. When X uses a
// property-only form (|->, not, always, a property instance, ...), only `clocking_event property_expr`
// applies, and the object is a clocked property (Sec 37.52, vpiClockingEvent + vpiPropertyExpr).
// Each of P1-P6 is `@(posedge clk1) a |=> @(posedge clk2) X`; the inner `@(posedge clk2) X` is the
// second operand of the |=> operation:
//   P1: X = (b |-> c)   -> clocked property, body vpiOverlapImplyOp
//   P2: X = not s_ab    -> clocked property, body vpiNotOp
//   P3: X = always b    -> clocked property, body vpiAlwaysOp
//   P4: X = b ##1 c     -> clocked sequence, body vpiCycleDelayOp
//   P5: X = (b ##1 c)   -> clocked sequence (parentheses do not change the kind)
//   P6: X = p_bc        -> clocked property, body the property instance p_bc
// Arguments: multiclock.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/clocked_property.h>
#include <hldb/clocked_seq.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/sequence_decl.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class MultiClockTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "multiclock.hlc"}); }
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

  // The `@(posedge clk2) X` operand of the assertion's `a |=> ...`.
  static const hldb::Any *getInner(std::string_view label) {
    const hldb::ConcurrentAssertions *const assertion = findAssertion(label);
    if (assertion == nullptr) return nullptr;
    const hldb::PropertySpec *const spec = assertion->getProperty<hldb::PropertySpec>();
    if (spec == nullptr) return nullptr;
    const hldb::Operation *const implication = spec->getPropertyExpr<hldb::Operation>();
    if ((implication == nullptr) || (implication->getOpType() != vpiNonOverlapImplyOp)) return nullptr;
    const hldb::AnyCollection *const operands = implication->getOperands();
    if ((operands == nullptr) || (operands->size() != 2)) return nullptr;
    return operands->at(1);
  }

  // The inner clocking event is posedge clk2.
  static void expectPosedgeClk2(const hldb::Expr *event) {
    ASSERT_NE(event, nullptr);
    ASSERT_EQ(event->getAnyType(), hldb::AnyType::Operation);
    const hldb::Operation *const posedge = static_cast<const hldb::Operation *>(event);
    EXPECT_EQ(posedge->getOpType(), vpiPosedgeOp);
    ASSERT_NE(posedge->getOperands(), nullptr);
    ASSERT_EQ(posedge->getOperands()->size(), 1u);
    const hldb::RefObj *const clock = any_cast<hldb::RefObj>(posedge->getOperands()->front());
    ASSERT_NE(clock, nullptr);
    EXPECT_EQ(clock->getName(), std::string_view("clk2"));
  }

  static void expectClockedProperty(std::string_view label, int32_t bodyOpType) {
    const hldb::Any *const inner = getInner(label);
    ASSERT_NE(inner, nullptr) << label;
    ASSERT_EQ(inner->getAnyType(), hldb::AnyType::ClockedProperty) << label;
    const hldb::ClockedProperty *const clocked = static_cast<const hldb::ClockedProperty *>(inner);
    expectPosedgeClk2(clocked->getClockingEvent());
    ASSERT_NE(clocked->getPropertyExpr(), nullptr) << label;
    ASSERT_EQ(clocked->getPropertyExpr()->getAnyType(), hldb::AnyType::Operation) << label;
    EXPECT_EQ(clocked->getPropertyExpr<hldb::Operation>()->getOpType(), bodyOpType) << label;
  }

  static void expectClockedSequence(std::string_view label) {
    const hldb::Any *const inner = getInner(label);
    ASSERT_NE(inner, nullptr) << label;
    ASSERT_EQ(inner->getAnyType(), hldb::AnyType::ClockedSeq) << label;
    const hldb::ClockedSeq *const clocked = static_cast<const hldb::ClockedSeq *>(inner);
    expectPosedgeClk2(clocked->getClockingEvent());
    ASSERT_NE(clocked->getSequenceExpr(), nullptr) << label;
    ASSERT_EQ(clocked->getSequenceExpr()->getAnyType(), hldb::AnyType::Operation) << label;
    EXPECT_EQ(clocked->getSequenceExpr<hldb::Operation>()->getOpType(), vpiCycleDelayOp) << label;
  }
};

TEST_F(MultiClockTest, CycleDelayOtherThanOneOrZero) {
  EXPECT_NE(findEvent(EventType::CompClockMismatch, "s_delay2", 21, 38), nullptr);
}

TEST_F(MultiClockTest, Intersect) {
  EXPECT_NE(findEvent(EventType::CompClockMismatch, "s_intersect", 22, 41), nullptr);
}

TEST_F(MultiClockTest, Within) {
  EXPECT_NE(findEvent(EventType::CompClockMismatch, "s_within", 23, 22), nullptr);
}

TEST_F(MultiClockTest, CycleDelayRange) {
  EXPECT_NE(findEvent(EventType::CompClockMismatch, "s_range", 24, 37), nullptr);
}

TEST_F(MultiClockTest, InAssertion) {
  EXPECT_NE(findEvent(EventType::CompClockMismatch, "A1", 27, 40), nullptr);
}

TEST_F(MultiClockTest, LeadingClockIsOnThePropertySpec) {
  const hldb::ConcurrentAssertions *const assertion = findAssertion("P1");
  ASSERT_NE(assertion, nullptr);
  const hldb::PropertySpec *const spec = assertion->getProperty<hldb::PropertySpec>();
  ASSERT_NE(spec, nullptr);
  const hldb::Operation *const posedge = spec->getClockingEvent<hldb::Operation>();
  ASSERT_NE(posedge, nullptr);
  EXPECT_EQ(posedge->getOpType(), vpiPosedgeOp);
}

TEST_F(MultiClockTest, ImplicationBodyIsClockedProperty) { expectClockedProperty("P1", vpiOverlapImplyOp); }

TEST_F(MultiClockTest, NotBodyIsClockedProperty) { expectClockedProperty("P2", vpiNotOp); }

TEST_F(MultiClockTest, AlwaysBodyIsClockedProperty) { expectClockedProperty("P3", vpiAlwaysOp); }

TEST_F(MultiClockTest, SequenceBodyIsClockedSequence) { expectClockedSequence("P4"); }

TEST_F(MultiClockTest, ParenthesizedSequenceBodyIsClockedSequence) { expectClockedSequence("P5"); }

TEST_F(MultiClockTest, PropertyInstanceBodyIsClockedProperty) {
  const hldb::Any *const inner = getInner("P6");
  ASSERT_NE(inner, nullptr);
  ASSERT_EQ(inner->getAnyType(), hldb::AnyType::ClockedProperty);
  const hldb::ClockedProperty *const clocked = static_cast<const hldb::ClockedProperty *>(inner);
  expectPosedgeClk2(clocked->getClockingEvent());
  ASSERT_NE(clocked->getPropertyExpr(), nullptr);
  ASSERT_EQ(clocked->getPropertyExpr()->getAnyType(), hldb::AnyType::PropertyInst);
  const hldb::PropertyInst *const inst = clocked->getPropertyExpr<hldb::PropertyInst>();
  const hldb::PropertyDecl *const decl = inst->getPropertyDecl();
  ASSERT_NE(decl, nullptr);
  EXPECT_EQ(decl->getName(), std::string_view("p_bc"));
  // Sec 37.51: a property instance's disable condition is its declaration's; p_bc has none.
  ASSERT_NE(decl->getPropertySpec(), nullptr);
  EXPECT_EQ(decl->getPropertySpec()->getDisableCondition(), nullptr);
  EXPECT_EQ(inst->getDisableCondition(), nullptr);
}

TEST_F(MultiClockTest, SingleDelayJoinsTwoClocks) {
  // @(posedge clk0) sig0 ##1 @(posedge clk1) sig1
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::SequenceDecl *const s = hldb::findByName<hldb::SequenceDecl>("s_concat1", m->getSequenceDecls());
  ASSERT_NE(s, nullptr);
  ASSERT_NE(s->getExpr(), nullptr);
  ASSERT_EQ(s->getExpr()->getAnyType(), hldb::AnyType::ClockedSeq);
  const hldb::ClockedSeq *const outer = s->getExpr<hldb::ClockedSeq>();
  ASSERT_NE(outer->getClockingEvent(), nullptr);
  ASSERT_NE(outer->getSequenceExpr(), nullptr);
  ASSERT_EQ(outer->getSequenceExpr()->getAnyType(), hldb::AnyType::Operation);
  const hldb::Operation *const delay = outer->getSequenceExpr<hldb::Operation>();
  EXPECT_EQ(delay->getOpType(), vpiCycleDelayOp);
  ASSERT_NE(delay->getOperands(), nullptr);
  ASSERT_EQ(delay->getOperands()->size(), 3u);
  ASSERT_EQ(delay->getOperands()->at(1)->getAnyType(), hldb::AnyType::ClockedSeq);
  EXPECT_NE(any_cast<hldb::ClockedSeq>(delay->getOperands()->at(1))->getClockingEvent(), nullptr);
  const hldb::Constant *const one = any_cast<hldb::Constant>(delay->getOperands()->at(2));
  ASSERT_NE(one, nullptr);
  EXPECT_EQ(one->getDecompile(), std::string_view("1"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
