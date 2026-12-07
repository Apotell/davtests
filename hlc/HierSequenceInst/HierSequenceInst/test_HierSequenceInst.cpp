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

// Tests for tests/HierSequenceInst/dut.sv
// IEEE 1800-2023 A.9.9 / 16.8: sequence_instance ::= ps_or_hierarchical_sequence_identifier [ (...) ],
// so a hierarchical sequence name used in a property or sequence expression is a sequence instance
// (37.51, 37.52). The reference is a ref obj whose path ends in that sequence instance, whose
// vpiSequenceDecl is the declaration; the ref obj's actual is the instance.
// The sequence a method is applied to is a sequence instance as well (16.13.6, "s.triggered"). A
// sequence instance is not an expression, so the call's vpiPrefix is a ref obj whose path ends in the
// instance and whose actual is the instance, whether the sequence is named plainly or hierarchically.
// Checked:
//   - b2.sb.s1 (line 33): through a modport port to a sequence in a clocking block (14.3, 25.5.5)
//   - cb.s2 (line 41): a clocking block of the same module
//   - a ##1 cb.s2 (line 42): the same reference inside a sequence expression
//   - s3.triggered (line 45): the receiver of a method, named plainly
//   - cb.s2.triggered (line 46): the receiver of a method, named hierarchically
//   - No errors: the whole file is legal

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/cover.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/program.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>
#include <hldb/wait_stmt.h>

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

namespace hlc {

class HierSequenceInstTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "HierSequenceInst.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The property expressions of the cover statements of a scope, in source order.
  static std::vector<const hldb::Any *> coverExpressions(const hldb::ConcurrentAssertionsCollection *assertions) {
    std::vector<const hldb::Any *> result;
    if (assertions == nullptr) return result;
    for (const hldb::ConcurrentAssertions *ca : *assertions) {
      const hldb::Cover *const cover = any_cast<hldb::Cover>(ca);
      if (cover == nullptr) continue;
      const hldb::PropertySpec *const spec = cover->getProperty<hldb::PropertySpec>();
      if (spec != nullptr) result.emplace_back(spec->getPropertyExpr());
    }
    return result;
  }

  // Checks that ref is a dotted reference with pathLength elements whose last element, and actual, is
  // a sequence instance of the sequence named name.
  static void expectSequenceInstance(const hldb::RefObj *ref, size_t pathLength, std::string_view name) {
    ASSERT_NE(ref, nullptr);
    ASSERT_NE(ref->getPathElems(), nullptr);
    ASSERT_EQ(ref->getPathElems()->size(), pathLength);

    const hldb::Any *const leaf = ref->getPathElems()->back();
    ASSERT_NE(leaf, nullptr);
    ASSERT_EQ(leaf->getAnyType(), hldb::AnyType::SequenceInst);
    const hldb::SequenceInst *const inst = static_cast<const hldb::SequenceInst *>(leaf);
    EXPECT_EQ(inst->getName(), name);
    ASSERT_NE(inst->getSequenceDecl(), nullptr);
    EXPECT_EQ(inst->getSequenceDecl()->getName(), name);
    EXPECT_TRUE((inst->getArguments() == nullptr) || inst->getArguments()->empty());

    EXPECT_EQ(ref->getActual(), leaf);
  }

  // The method call of the index-th wait statement of local_ref's initial block.
  static const hldb::MethodFuncCall *waitCondition(size_t index) {
    const hldb::Module *const m = hldb::findByDefName<hldb::Module>("local_ref", m_design->getAllModules());
    if ((m == nullptr) || (m->getProcesses() == nullptr) || (m->getProcesses()->size() != 1)) return nullptr;
    const hldb::Initial *const init = any_cast<hldb::Initial>(m->getProcesses()->front());
    const hldb::Begin *const body = (init != nullptr) ? init->getStmt<hldb::Begin>() : nullptr;
    if ((body == nullptr) || (body->getStmts() == nullptr) || (body->getStmts()->size() <= index)) return nullptr;
    const hldb::WaitStmt *const wait = any_cast<hldb::WaitStmt>(body->getStmts()->at(index));
    return (wait != nullptr) ? wait->getCondition<hldb::MethodFuncCall>() : nullptr;
  }
};

TEST_F(HierSequenceInstTest, ThroughModportPort) {
  const hldb::Program *const t = hldb::findByDefName<hldb::Program>("T", m_design->getAllPrograms());
  ASSERT_NE(t, nullptr);
  const std::vector<const hldb::Any *> exprs = coverExpressions(t->getConcurrentAssertions());
  ASSERT_EQ(exprs.size(), 1u);
  expectSequenceInstance(any_cast<hldb::RefObj>(exprs[0]), 3, "s1");
}

TEST_F(HierSequenceInstTest, LocalClockingBlock) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("local_ref", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const std::vector<const hldb::Any *> exprs = coverExpressions(m->getConcurrentAssertions());
  ASSERT_EQ(exprs.size(), 2u);
  expectSequenceInstance(any_cast<hldb::RefObj>(exprs[0]), 2, "s2");
}

TEST_F(HierSequenceInstTest, InsideSequenceExpression) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("local_ref", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const std::vector<const hldb::Any *> exprs = coverExpressions(m->getConcurrentAssertions());
  ASSERT_EQ(exprs.size(), 2u);

  // a ##1 cb.s2: the last operand of the sequence operation is the reference.
  const hldb::Operation *const op = any_cast<hldb::Operation>(exprs[1]);
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_FALSE(op->getOperands()->empty());
  expectSequenceInstance(any_cast<hldb::RefObj>(op->getOperands()->back()), 2, "s2");
}

TEST_F(HierSequenceInstTest, MethodReceiverNamedPlainly) {
  // wait (s3.triggered): the prefix is a ref obj whose one path element, and actual, is the instance s3.
  const hldb::MethodFuncCall *const call = waitCondition(0);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("triggered"));
  expectSequenceInstance(any_cast<hldb::RefObj>(call->getPrefix()), 1, "s3");
}

TEST_F(HierSequenceInstTest, MethodReceiverNamedHierarchically) {
  // wait (cb.s2.triggered): the prefix is the reference cb.s2, ending in the instance s2.
  const hldb::MethodFuncCall *const call = waitCondition(1);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("triggered"));
  expectSequenceInstance(any_cast<hldb::RefObj>(call->getPrefix()), 2, "s2");
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(HierSequenceInstTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
