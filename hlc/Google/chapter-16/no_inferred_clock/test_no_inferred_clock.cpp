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

// IEEE 1800-2023 Sec 16.16: a concurrent assertion shall have a clock: its own clocking event, a
// clock inferred from an enclosing procedure with an event control (Sec 16.14.6), or the default
// clocking of its scope (Sec 14.12). A_PLAIN, C_PLAIN, A_INIT (an initial procedure has no event
// control) and A_PROP (a named property without a clock) have none. A_EXPL, A_NAMED, A_PROC and
// A_DEF are clocked.
//
// Sec 37.50 detail 1: vpiClockingEvent of a concurrent assertion "is always the actual clocking event
// on which the assertion is being evaluated, regardless of whether this is explicit or implicit
// (inferred)"; vpiIsClockInferred tells which. Sec 37.49: vpiClockingBlock is the clocking block the
// clock comes from. Sec 16.16 resolves the clock:
//   d) a clocking event written in the assertion: A_EXPL, A_CB_EVENT (@(cb), from block cb), C_SEQ;
//   c) a clock inferred from the enclosing procedure (Sec 16.14.6): A_PROC; A_OR, whose posedge rst
//      cannot be inferred because rst is used in the procedure, leaving posedge clk2; none for
//      A_DELAY (a blocking delay), which takes the default clocking;
//   a) the default clocking, also for an instance of a clocked property (A_OWN_DEF: the default is the
//      leading clocking event, as for a5/a6 in the Sec 16.16 examples): A_DEF, A_DELAY, A_OWN_DEF;
//   f) otherwise the leading clock of the instantiated declaration: A_NAMED, B_OWN, B_SEQ (through
//      "not s_pos"), and B_MEMBER, declared in clocking block cb2 (b 1).
// A_PLAIN, C_PLAIN, A_INIT and A_PROP have no clock. The clocking event is the one written in the
// source, not a copy: it keeps its own parent.
// Arguments: no_inferred_clock.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assert_stmt.h>
#include <hldb/begin.h>
#include <hldb/clocked_seq.h>
#include <hldb/clocking_block.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/cover.h>
#include <hldb/delay_control.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/property_spec.h>
#include <hldb/ref_obj.h>
#include <hldb/sequence_decl.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>
#include <tuple>

namespace hlc {

class NoInferredClockTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "no_inferred_clock.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *findModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The assertion labeled `label` in the statement `stmt`, looking through the begin-end blocks and
  // the event and delay controls the procedures of this design are written with.
  static const hldb::ConcurrentAssertions *findAssertionInStmt(const hldb::Any *stmt, std::string_view label) {
    if (stmt == nullptr) return nullptr;
    if (const hldb::ConcurrentAssertions *const assertion = any_cast<hldb::ConcurrentAssertions>(stmt)) {
      return (assertion->getLabel() == label) ? assertion : nullptr;
    }
    if (const hldb::Begin *const block = any_cast<hldb::Begin>(stmt)) {
      if (block->getStmts() == nullptr) return nullptr;
      for (const hldb::Any *const child : *block->getStmts()) {
        if (const hldb::ConcurrentAssertions *const found = findAssertionInStmt(child, label)) return found;
      }
      return nullptr;
    }
    if (const hldb::EventControl *const ec = any_cast<hldb::EventControl>(stmt)) {
      return findAssertionInStmt(ec->getStmt(), label);
    }
    if (const hldb::DelayControl *const dc = any_cast<hldb::DelayControl>(stmt)) {
      return findAssertionInStmt(dc->getStmt(), label);
    }
    return nullptr;
  }

  // Assertions are named by their label, which is not their vpiName. A concurrent assertion written in
  // a procedure (Sec 16.14.6) is a statement of that procedure, not a module item.
  static const hldb::ConcurrentAssertions *findAssertion(const hldb::Module *module, std::string_view label) {
    if (module == nullptr) return nullptr;
    if (module->getConcurrentAssertions() != nullptr) {
      for (const hldb::ConcurrentAssertions *assertion : *module->getConcurrentAssertions()) {
        if ((assertion != nullptr) && (assertion->getLabel() == label)) return assertion;
      }
    }
    if (module->getProcesses() != nullptr) {
      for (const hldb::Process *const process : *module->getProcesses()) {
        if (const hldb::ConcurrentAssertions *const found = findAssertionInStmt(process->getStmt(), label)) {
          return found;
        }
      }
    }
    return nullptr;
  }

  // vpiClockingBlock, declared by each kind of concurrent assertion.
  static const hldb::ClockingBlock *getClockingBlock(const hldb::ConcurrentAssertions *assertion) {
    switch (assertion->getAnyType()) {
      case hldb::AnyType::Assert: return static_cast<const hldb::Assert *>(assertion)->getClockingBlock();
      case hldb::AnyType::Cover: return static_cast<const hldb::Cover *>(assertion)->getClockingBlock();
      default: return nullptr;
    }
  }

  // The clocking event of a clocking block: the expression of its event control.
  static const hldb::Any *getBlockEvent(const hldb::ClockingBlock *block) {
    if ((block == nullptr) || (block->getClockingEvent() == nullptr)) return nullptr;
    return block->getClockingEvent()->getCondition();
  }

  static const hldb::PropertyDecl *findProperty(const hldb::Module *module, std::string_view name) {
    return (module == nullptr) ? nullptr : hldb::findByName<hldb::PropertyDecl>(name, module->getPropertyDecls());
  }

  // `event` is "<edge> <name>".
  static void expectEdge(const hldb::Any *event, int32_t opType, std::string_view name) {
    ASSERT_NE(event, nullptr);
    ASSERT_EQ(event->getAnyType(), hldb::AnyType::Operation);
    const hldb::Operation *const op = static_cast<const hldb::Operation *>(event);
    EXPECT_EQ(op->getOpType(), opType);
    ASSERT_NE(op->getOperands(), nullptr);
    ASSERT_FALSE(op->getOperands()->empty());
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(op->getOperands()->front());
    ASSERT_NE(ref, nullptr);
    EXPECT_EQ(ref->getName(), name);
  }

  // The assertion is evaluated on the default clocking of its module, inferred (Sec 16.16 a).
  static void expectDefaultClocking(const hldb::Module *module, std::string_view label) {
    ASSERT_NE(module, nullptr);
    const hldb::ConcurrentAssertions *const a = findAssertion(module, label);
    ASSERT_NE(a, nullptr);
    const hldb::ClockingBlock *const block = module->getDefaultClocking();
    ASSERT_NE(block, nullptr);
    ASSERT_NE(getBlockEvent(block), nullptr);
    EXPECT_EQ(a->getClockingEvent(), getBlockEvent(block));
    EXPECT_TRUE(a->getIsClockInferred());
    EXPECT_EQ(getClockingBlock(a), block);
  }

  static void expectNoClock(const hldb::Module *module, std::string_view label) {
    const hldb::ConcurrentAssertions *const a = findAssertion(module, label);
    ASSERT_NE(a, nullptr);
    EXPECT_EQ(a->getClockingEvent(), nullptr);
    EXPECT_FALSE(a->getIsClockInferred());
    EXPECT_EQ(getClockingBlock(a), nullptr);
  }
};

TEST_F(NoInferredClockTest, ReportsUnclockedAssert) {
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, "A_PLAIN", 19, 12), nullptr);
}

TEST_F(NoInferredClockTest, ReportsUnclockedCover) {
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, "C_PLAIN", 20, 12), nullptr);
}

TEST_F(NoInferredClockTest, ReportsAssertInInitialProcedure) {
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, "A_INIT", 22, 13), nullptr);
}

TEST_F(NoInferredClockTest, ReportsInstanceOfUnclockedProperty) {
  EXPECT_NE(findEvent(EventType::CompNoInferredClock, "A_PROP", 42, 11), nullptr);
}

TEST_F(NoInferredClockTest, ExplicitClockIsOnThePropertySpec) {
  const hldb::ConcurrentAssertions *const a = findAssertion(findModule("m_clocked"), "A_EXPL");
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getProperty(), nullptr);
  ASSERT_EQ(a->getProperty()->getAnyType(), hldb::AnyType::PropertySpec);
  EXPECT_NE(a->getProperty<hldb::PropertySpec>()->getClockingEvent(), nullptr);
}

TEST_F(NoInferredClockTest, NamedPropertyCarriesItsClock) {
  const hldb::ConcurrentAssertions *const a = findAssertion(findModule("m_clocked"), "A_NAMED");
  ASSERT_NE(a, nullptr);
  const hldb::PropertySpec *const spec = a->getProperty<hldb::PropertySpec>();
  ASSERT_NE(spec, nullptr);
  ASSERT_NE(spec->getPropertyExpr(), nullptr);
  ASSERT_EQ(spec->getPropertyExpr()->getAnyType(), hldb::AnyType::PropertyInst);
  const hldb::PropertyDecl *const decl = spec->getPropertyExpr<hldb::PropertyInst>()->getPropertyDecl();
  ASSERT_NE(decl, nullptr);
  EXPECT_EQ(decl->getName(), std::string_view("p_clk"));
  ASSERT_NE(decl->getPropertySpec(), nullptr);
  EXPECT_NE(decl->getPropertySpec()->getClockingEvent(), nullptr);
}

TEST_F(NoInferredClockTest, DefaultClockingOfTheScope) {
  const hldb::Module *const m = findModule("m_default");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m->getDefaultClocking(), nullptr);
  EXPECT_EQ(m->getDefaultClocking()->getName(), std::string_view("cb"));
  EXPECT_NE(findAssertion(m, "A_DEF"), nullptr);
}

TEST_F(NoInferredClockTest, WrittenClockIsTheAssertionClock) {
  const hldb::ConcurrentAssertions *const a = findAssertion(findModule("m_clocked"), "A_EXPL");
  ASSERT_NE(a, nullptr);
  const hldb::PropertySpec *const spec = a->getProperty<hldb::PropertySpec>();
  ASSERT_NE(spec, nullptr);
  ASSERT_NE(spec->getClockingEvent(), nullptr);
  EXPECT_EQ(a->getClockingEvent(), spec->getClockingEvent());
  EXPECT_EQ(a->getClockingEvent()->getParent(), spec);
  EXPECT_FALSE(a->getIsClockInferred());
  EXPECT_EQ(getClockingBlock(a), nullptr);
  expectEdge(a->getClockingEvent(), vpiPosedgeOp, "clk");
}

TEST_F(NoInferredClockTest, WrittenClockingBlockEvent) {
  const hldb::Module *const m = findModule("m_resolution");
  const hldb::ConcurrentAssertions *const a = findAssertion(m, "A_CB_EVENT");
  ASSERT_NE(a, nullptr);
  const hldb::PropertySpec *const spec = a->getProperty<hldb::PropertySpec>();
  ASSERT_NE(spec, nullptr);
  ASSERT_NE(spec->getClockingEvent(), nullptr);
  EXPECT_EQ(a->getClockingEvent(), spec->getClockingEvent());
  EXPECT_FALSE(a->getIsClockInferred());
  ASSERT_NE(m->getDefaultClocking(), nullptr);
  EXPECT_EQ(getClockingBlock(a), m->getDefaultClocking());
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(a->getClockingEvent());
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("cb"));
}

TEST_F(NoInferredClockTest, CoverSequenceWrittenClock) {
  const hldb::ConcurrentAssertions *const c = findAssertion(findModule("m_resolution"), "C_SEQ");
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getClockingEvent(), nullptr);
  EXPECT_EQ(c->getClockingEvent()->getParent(), c);
  EXPECT_FALSE(c->getIsClockInferred());
  EXPECT_EQ(getClockingBlock(c), nullptr);
  expectEdge(c->getClockingEvent(), vpiPosedgeOp, "clk");
}

TEST_F(NoInferredClockTest, ClockInferredFromProcedure) {
  const hldb::ConcurrentAssertions *const a = findAssertion(findModule("m_clocked"), "A_PROC");
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getClockingEvent(), nullptr);
  EXPECT_TRUE(a->getIsClockInferred());
  EXPECT_EQ(getClockingBlock(a), nullptr);
  expectEdge(a->getClockingEvent(), vpiPosedgeOp, "clk");
  // The event expression of the procedure's event control.
  ASSERT_NE(a->getClockingEvent()->getParent(), nullptr);
  EXPECT_EQ(a->getClockingEvent()->getParent()->getAnyType(), hldb::AnyType::EventControl);
}

TEST_F(NoInferredClockTest, ClockInferredFromTheOneUnusedEventExpression) {
  const hldb::ConcurrentAssertions *const a = findAssertion(findModule("m_resolution"), "A_OR");
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getClockingEvent(), nullptr);
  EXPECT_TRUE(a->getIsClockInferred());
  EXPECT_EQ(getClockingBlock(a), nullptr);
  expectEdge(a->getClockingEvent(), vpiPosedgeOp, "clk2");
  const hldb::Operation *const list = any_cast<hldb::Operation>(a->getClockingEvent()->getParent());
  ASSERT_NE(list, nullptr);
  EXPECT_EQ(list->getOpType(), vpiEventOrOp);
}

TEST_F(NoInferredClockTest, DefaultClockingClocksTheAssertion) {
  expectDefaultClocking(findModule("m_default"), "A_DEF");
}

TEST_F(NoInferredClockTest, BlockingDelayPreventsProcedureInference) {
  expectDefaultClocking(findModule("m_resolution"), "A_DELAY");
}

TEST_F(NoInferredClockTest, DefaultClockingLeadsAClockedPropertyInstance) {
  expectDefaultClocking(findModule("m_resolution"), "A_OWN_DEF");
}

TEST_F(NoInferredClockTest, LeadingClockOfTheInstantiatedProperty) {
  for (const auto &[module, label, property] :
       {std::tuple<std::string_view, std::string_view, std::string_view>{"m_clocked", "A_NAMED", "p_clk"},
        std::tuple<std::string_view, std::string_view, std::string_view>{"m_instances", "B_OWN", "p_neg"}}) {
    SCOPED_TRACE(label);
    const hldb::Module *const m = findModule(module);
    const hldb::ConcurrentAssertions *const a = findAssertion(m, label);
    ASSERT_NE(a, nullptr);
    const hldb::PropertyDecl *const decl = findProperty(m, property);
    ASSERT_NE(decl, nullptr);
    ASSERT_NE(decl->getPropertySpec(), nullptr);
    ASSERT_NE(decl->getPropertySpec()->getClockingEvent(), nullptr);
    EXPECT_EQ(a->getClockingEvent(), decl->getPropertySpec()->getClockingEvent());
    EXPECT_TRUE(a->getIsClockInferred());
    EXPECT_EQ(getClockingBlock(a), nullptr);
  }
}

TEST_F(NoInferredClockTest, LeadingClockOfAnInstantiatedSequence) {
  const hldb::Module *const m = findModule("m_instances");
  ASSERT_NE(m, nullptr);
  const hldb::ConcurrentAssertions *const a = findAssertion(m, "B_SEQ");
  ASSERT_NE(a, nullptr);
  const hldb::SequenceDecl *const decl = hldb::findByName<hldb::SequenceDecl>("s_pos", m->getSequenceDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::ClockedSeq *const clocked = any_cast<hldb::ClockedSeq>(decl->getExpr());
  ASSERT_NE(clocked, nullptr);
  ASSERT_NE(clocked->getClockingEvent(), nullptr);
  EXPECT_EQ(a->getClockingEvent(), clocked->getClockingEvent());
  EXPECT_TRUE(a->getIsClockInferred());
  EXPECT_EQ(getClockingBlock(a), nullptr);
  expectEdge(a->getClockingEvent(), vpiPosedgeOp, "clk");
}

TEST_F(NoInferredClockTest, PropertyOfAClockingBlockTakesItsClock) {
  const hldb::Module *const m = findModule("m_instances");
  ASSERT_NE(m, nullptr);
  const hldb::ConcurrentAssertions *const a = findAssertion(m, "B_MEMBER");
  ASSERT_NE(a, nullptr);
  const hldb::ClockingBlock *const block = hldb::findByName<hldb::ClockingBlock>("cb2", m->getClockingBlocks());
  ASSERT_NE(block, nullptr);
  ASSERT_NE(getBlockEvent(block), nullptr);
  EXPECT_EQ(a->getClockingEvent(), getBlockEvent(block));
  EXPECT_TRUE(a->getIsClockInferred());
  EXPECT_EQ(getClockingBlock(a), block);
  expectEdge(a->getClockingEvent(), vpiPosedgeOp, "clk2");
}

TEST_F(NoInferredClockTest, UnclockedAssertionsHaveNoClock) {
  expectNoClock(findModule("m_unclocked"), "A_PLAIN");
  expectNoClock(findModule("m_unclocked"), "C_PLAIN");
  expectNoClock(findModule("m_unclocked"), "A_INIT");
  expectNoClock(findModule("m_named_unclocked"), "A_PROP");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
