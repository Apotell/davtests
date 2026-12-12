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

// Tests for tests/PoundDelay/dut.sv
//
//    1  module top;
//    2  property inq2(r1,r2);
//    3  @(posedge clk) a ##[r1:r2] b ##2 1'b1 |=> d;
//    4  endproperty
//    5  endmodule
//
// What the standard (IEEE 1800-2023) requires:
//   - 16.12: inq2 is a named property with the two untyped formal arguments r1 and r2.
//   - 16.12 / 16.13: @(posedge clk) is the clocking event; the property expression is the
//     non-overlapped implication (|=>) whose antecedent is the sequence a ##[r1:r2] b ##2 1'b1 and
//     whose consequent is d.
//   - 16.7: ##[r1:r2] is a cycle delay range; ## is left-associative, so the antecedent is
//     (a ##[r1:r2] b) ##2 1'b1. The range bounds r1 and r2 are references to the formal arguments.
//   - clk, a, b and d are declared nowhere: every simple identifier that is not a formal must
//     resolve to a declaration (23.9), so each one is an error.
//
// Checked (definition model, getAllModules()):
//   - PropertyInq2HasTwoFormals, ClockingEventIsPosedgeClk, ExpressionIsNonOverlappedImplication,
//     AntecedentNestsTheCycleDelays, RangeBoundsBindToTheFormals, UndeclaredNamesAreReported.
// Not checked:
//   - The order of the operands inside a cycle delay operation beyond what the tests name: the
//     standard defines no operand order for it.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/prop_formal_decl.h>
#include <hldb/property_decl.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PoundDelayTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "PoundDelay.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::PropertyDecl *getInq2() {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::PropertyDecl>("inq2", top->getPropertyDecls());
  }

  static const hldb::Operation *getImplication() {
    const hldb::PropertyDecl *const p = getInq2();
    if ((p == nullptr) || (p->getPropertySpec() == nullptr)) return nullptr;
    return any_cast<hldb::Operation>(p->getPropertySpec()->getPropertyExpr());
  }

  // a ##[r1:r2] b: the inner cycle delay of the antecedent.
  static const hldb::Operation *getRangeDelay() {
    const hldb::Operation *const imply = getImplication();
    if ((imply == nullptr) || (imply->getOperands() == nullptr) || imply->getOperands()->empty()) return nullptr;
    const hldb::Operation *const outer = any_cast<hldb::Operation>(imply->getOperands()->at(0));
    if ((outer == nullptr) || (outer->getOperands() == nullptr) || outer->getOperands()->empty()) return nullptr;
    return any_cast<hldb::Operation>(outer->getOperands()->at(0));
  }

  // The operand of 'op' that is a reference named 'name', or nullptr.
  static const hldb::RefObj *getRefOperand(const hldb::Operation *op, std::string_view name) {
    return (op == nullptr) ? nullptr : hldb::findByName<hldb::RefObj>(name, op->getOperands());
  }
};

TEST_F(PoundDelayTest, PropertyInq2HasTwoFormals) {
  const hldb::PropertyDecl *const p = getInq2();
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getPropFormalDecls(), nullptr);
  ASSERT_EQ(p->getPropFormalDecls()->size(), 2u);
  EXPECT_EQ(p->getPropFormalDecls()->at(0)->getName(), std::string_view("r1"));
  EXPECT_EQ(p->getPropFormalDecls()->at(1)->getName(), std::string_view("r2"));
}

TEST_F(PoundDelayTest, ClockingEventIsPosedgeClk) {
  const hldb::PropertyDecl *const p = getInq2();
  ASSERT_NE(p, nullptr);
  ASSERT_NE(p->getPropertySpec(), nullptr);
  const hldb::Operation *const clk = any_cast<hldb::Operation>(p->getPropertySpec()->getClockingEvent());
  ASSERT_NE(clk, nullptr);
  EXPECT_EQ(clk->getOpType(), vpiPosedgeOp);
  ASSERT_NE(getRefOperand(clk, "clk"), nullptr);
}

TEST_F(PoundDelayTest, ExpressionIsNonOverlappedImplication) {
  const hldb::Operation *const imply = getImplication();
  ASSERT_NE(imply, nullptr);
  EXPECT_EQ(imply->getOpType(), vpiNonOverlapImplyOp);
  ASSERT_NE(imply->getOperands(), nullptr);
  ASSERT_EQ(imply->getOperands()->size(), 2u);
  const hldb::RefObj *const d = any_cast<hldb::RefObj>(imply->getOperands()->at(1));
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->getName(), std::string_view("d"));
}

TEST_F(PoundDelayTest, AntecedentNestsTheCycleDelays) {
  const hldb::Operation *const imply = getImplication();
  ASSERT_NE(imply, nullptr);
  ASSERT_NE(imply->getOperands(), nullptr);
  ASSERT_FALSE(imply->getOperands()->empty());
  const hldb::Operation *const outer = any_cast<hldb::Operation>(imply->getOperands()->at(0));
  ASSERT_NE(outer, nullptr) << "the antecedent is (a ##[r1:r2] b) ##2 1'b1";
  EXPECT_EQ(outer->getOpType(), vpiCycleDelayOp);
  ASSERT_NE(outer->getOperands(), nullptr);
  bool hasTwo = false;
  bool hasOneBit = false;
  for (const hldb::Any *const operand : *outer->getOperands()) {
    if (const hldb::Constant *const c = any_cast<hldb::Constant>(operand)) {
      if (c->getDecompile() == std::string_view("2")) hasTwo = true;
      if (c->getDecompile() == std::string_view("1'b1")) hasOneBit = true;
    }
  }
  EXPECT_TRUE(hasTwo) << "##2";
  EXPECT_TRUE(hasOneBit) << "1'b1";

  const hldb::Operation *const inner = getRangeDelay();
  ASSERT_NE(inner, nullptr) << "the left operand of ##2 is a ##[r1:r2] b";
  EXPECT_EQ(inner->getOpType(), vpiCycleDelayOp);
  EXPECT_NE(getRefOperand(inner, "a"), nullptr);
  EXPECT_NE(getRefOperand(inner, "b"), nullptr);
}

TEST_F(PoundDelayTest, RangeBoundsBindToTheFormals) {
  const hldb::PropertyDecl *const p = getInq2();
  ASSERT_NE(p, nullptr);
  const hldb::Operation *const inner = getRangeDelay();
  ASSERT_NE(inner, nullptr);
  for (std::string_view name : {"r1", "r2"}) {
    const hldb::RefObj *const ref = getRefOperand(inner, name);
    ASSERT_NE(ref, nullptr) << name << " is a bound of ##[r1:r2]";
    EXPECT_EQ(ref->getActual(), hldb::findByName<hldb::PropFormalDecl>(name, p->getPropFormalDecls())) << name;
  }
}

TEST_F(PoundDelayTest, UndeclaredNamesAreReported) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "clk", 3, 11), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "a", 3, 16), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "b", 3, 28), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "d", 3, 43), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
