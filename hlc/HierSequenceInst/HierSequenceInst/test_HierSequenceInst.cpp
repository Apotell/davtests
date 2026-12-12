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
// (37.51, 37.52) whose vpiSequenceDecl is the declaration. The instance sits where the name is
// written; the scope it is named through (cb in cb.s2) is a reference held by the instance as its
// vpiPrefix (an HLDB extension).
// The sequence a method is applied to is a sequence instance as well (16.13.6, "s.triggered"): the
// call's vpiPrefix (37.42 detail 2), whether the sequence is named plainly or hierarchically.
// Checked:
//   - b2.sb.s1 (line 33): through a modport port to a sequence in a clocking block (14.3, 25.5.5)
//   - cb.s2 (line 41): a clocking block of the same module
//   - a ##1 cb.s2 (line 42): the same reference inside a sequence expression
//   - s3.triggered (line 45): the receiver of a method, named plainly
//   - cb.s2.triggered (line 46): the receiver of a method, named hierarchically
//   - No errors: the whole file is legal

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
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
#include <hldb/sv_vpi_user.h>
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
  // The property specifications of the cover statements of a scope, in source order.
  static std::vector<const hldb::PropertySpec *> coverSpecs(const hldb::ConcurrentAssertionsCollection *assertions) {
    std::vector<const hldb::PropertySpec *> result;
    if (assertions == nullptr) return result;
    for (const hldb::ConcurrentAssertions *ca : *assertions) {
      const hldb::Cover *const cover = any_cast<hldb::Cover>(ca);
      if (cover == nullptr) continue;
      const hldb::PropertySpec *const spec = cover->getProperty<hldb::PropertySpec>();
      if (spec != nullptr) result.emplace_back(spec);
    }
    return result;
  }

  // Checks that expr is a sequence instance, without arguments, of the sequence named name, owned by
  // owner. scope is the names it is written through, in order (b2.sb in b2.sb.s1; empty for a plain
  // name): its vpiPrefix is a reference to them, bound to the clocking block named last.
  static void expectSequenceInstance(const hldb::Any *expr, const hldb::Any *owner,
                                     const std::vector<std::string_view> &scope, std::string_view name) {
    ASSERT_NE(expr, nullptr);
    ASSERT_EQ(expr->getAnyType(), hldb::AnyType::SequenceInst) << "'" << name << "' is a sequence instance";
    const hldb::SequenceInst *const inst = static_cast<const hldb::SequenceInst *>(expr);
    EXPECT_EQ(inst->getParent(), owner);
    EXPECT_EQ(inst->getName(), name);
    ASSERT_NE(inst->getSequenceDecl(), nullptr);
    EXPECT_EQ(inst->getSequenceDecl()->getName(), name);
    EXPECT_TRUE((inst->getArguments() == nullptr) || inst->getArguments()->empty());

    if (scope.empty()) {
      EXPECT_EQ(inst->getPrefix(), nullptr) << "'" << name << "' is a plain name";
      return;
    }
    const hldb::RefObj *const prefix = inst->getPrefix<hldb::RefObj>();
    ASSERT_NE(prefix, nullptr) << "the scope '" << name << "' is named through";
    EXPECT_EQ(prefix->getParent(), inst);
    if (scope.size() == 1) {
      EXPECT_EQ(prefix->getName(), scope.front());
    } else {
      ASSERT_NE(prefix->getPathElems(), nullptr);
      ASSERT_EQ(prefix->getPathElems()->size(), scope.size());
      for (size_t i = 0; i < scope.size(); ++i) {
        EXPECT_EQ(prefix->getPathElems()->at(i)->getName(), scope[i]) << "scope element " << i;
      }
    }
    ASSERT_NE(prefix->getActual(), nullptr) << "the scope '" << name << "' is named through must bind";
    ASSERT_EQ(prefix->getActual()->getAnyType(), hldb::AnyType::ClockingBlock)
        << "the scope is the clocking block the sequence is declared in (14.3)";
    EXPECT_EQ(prefix->getActual()->getName(), scope.back());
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
  const std::vector<const hldb::PropertySpec *> specs = coverSpecs(t->getConcurrentAssertions());
  ASSERT_EQ(specs.size(), 1u);
  expectSequenceInstance(specs[0]->getPropertyExpr(), specs[0], {"b2", "sb"}, "s1");
}

TEST_F(HierSequenceInstTest, LocalClockingBlock) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("local_ref", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const std::vector<const hldb::PropertySpec *> specs = coverSpecs(m->getConcurrentAssertions());
  ASSERT_EQ(specs.size(), 2u);
  expectSequenceInstance(specs[0]->getPropertyExpr(), specs[0], {"cb"}, "s2");
}

TEST_F(HierSequenceInstTest, InsideSequenceExpression) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("local_ref", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const std::vector<const hldb::PropertySpec *> specs = coverSpecs(m->getConcurrentAssertions());
  ASSERT_EQ(specs.size(), 2u);

  // a ##1 cb.s2: the instance is an operand of the sequence operation (37.54).
  const hldb::Operation *const op = any_cast<hldb::Operation>(specs[1]->getPropertyExpr());
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiCycleDelayOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_GE(op->getOperands()->size(), 2u) << "37.54 detail 3: lhs sequence, rhs sequence, delay";
  expectSequenceInstance(op->getOperands()->at(1), op, {"cb"}, "s2");
}

TEST_F(HierSequenceInstTest, MethodReceiverNamedPlainly) {
  // wait (s3.triggered): the call's prefix is the instance s3.
  const hldb::MethodFuncCall *const call = waitCondition(0);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("triggered"));
  expectSequenceInstance(call->getPrefix(), call, {}, "s3");
}

TEST_F(HierSequenceInstTest, MethodReceiverNamedHierarchically) {
  // wait (cb.s2.triggered): the call's prefix is the instance s2, named through cb.
  const hldb::MethodFuncCall *const call = waitCondition(1);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("triggered"));
  expectSequenceInstance(call->getPrefix(), call, {"cb"}, "s2");
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(HierSequenceInstTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

// HLC warns on every program block that programs are discouraged in favor of UVM; the warning
// names the program at its declaration.
TEST_F(HierSequenceInstTest, ProgramUsageWarning) {
  EXPECT_NE(findEvent(EventType::CompProgramObsoleteUsage, "T", 32, 9), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
