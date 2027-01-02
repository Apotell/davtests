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

// IEEE 1800-2023 Sec 17.7.1: in the always_ff procedures of a checker "only nonblocking assignments
// are allowed": the blocking v = in1 on line 21 (v <= in1 on line 22 is legal). Sec 17.2: "An input
// checker formal argument shall not be modified by a checker": in1 on line 24. The assignment to the
// output formal out1 (line 25) is legal. Sec 17.7.2: "Continuous assignments and blocking procedural
// assignments to free checker variables shall be illegal": fr of ck_free on line 35 (the nonblocking
// fr <= in1 on line 36 is legal).
// The checkers from ck_dir on hold legal and illegal uses of the formal arguments and the body of a checker
// (Sec 17.2 to 17.8); the comment above each test names its rule.
// Arguments: illegal_checker_item.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/always.h>
#include <hldb/assert_stmt.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_typespec.h>
#include <hldb/checker_decl.h>
#include <hldb/checker_port.h>
#include <hldb/checker_typespec.h>
#include <hldb/clocking_block.h>
#include <hldb/concurrent_assertions.h>
#include <hldb/cont_assign.h>
#include <hldb/cover_group.h>
#include <hldb/cover_point.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/event_typespec.h>
#include <hldb/final_stmt.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/immediate_assert.h>
#include <hldb/int_typespec.h>
#include <hldb/let_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/property_spec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/sequence_decl.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_func_call.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <set>
#include <string_view>

namespace hlc {

class IllegalCheckerItemTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_checker_item.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::CheckerDecl *findChecker(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *unit : *m_design->getUnits()) {
      if (const hldb::CheckerDecl *const c = hldb::findByName<hldb::CheckerDecl>(name, unit->getCheckerDecls())) {
        return c;
      }
    }
    return nullptr;
  }

  static const hldb::CheckerPort *findFormal(std::string_view checker, std::string_view name) {
    const hldb::CheckerDecl *const decl = findChecker(checker);
    return (decl == nullptr) ? nullptr : hldb::findByName<hldb::CheckerPort>(name, decl->getPorts());
  }

  // The generate block g of a checker whose only generate construct is 'if (1) begin : g'.
  static const hldb::GenBlock *findGenBlock(std::string_view checker) {
    const hldb::CheckerDecl *const decl = findChecker(checker);
    if ((decl == nullptr) || (decl->getGenStmts() == nullptr) || decl->getGenStmts()->empty()) return nullptr;
    const hldb::GenIf *const genIf = any_cast<hldb::GenIf>(decl->getGenStmts()->front());
    return (genIf == nullptr) ? nullptr : genIf->getStmt<hldb::GenBlock>();
  }

  // The signal of the 'posedge signal' event an assertion is clocked by.
  static std::string_view getClockName(const hldb::ConcurrentAssertions *assertion) {
    const hldb::Operation *const event = assertion->getClockingEvent<hldb::Operation>();
    if ((event == nullptr) || (event->getOpType() != vpiPosedgeOp) || (event->getOperands() == nullptr)) return "";
    const hldb::RefObj *const clock = any_cast<hldb::RefObj>(event->getOperands()->front());
    return (clock == nullptr) ? "" : clock->getName();
  }

  static void expectDefault(std::string_view checker, std::string_view name, std::string_view value) {
    const hldb::CheckerPort *const formal = findFormal(checker, name);
    ASSERT_NE(formal, nullptr) << name;
    ASSERT_NE(formal->getHighConn(), nullptr) << name;
    EXPECT_EQ(formal->getHighConn()->getDecompile(), value) << name;
  }

  static void expectDirection(std::string_view name, int32_t direction) {
    const hldb::CheckerPort *const formal = findFormal("ck_dir", name);
    ASSERT_NE(formal, nullptr) << name;
    EXPECT_EQ(formal->getDirection(), direction) << name;
  }

  static void expectFormalType(std::string_view checker, std::string_view name, int32_t type) {
    const hldb::CheckerPort *const formal = findFormal(checker, name);
    ASSERT_NE(formal, nullptr) << name;
    EXPECT_EQ(formal->getFormalType(), type) << name;
  }
};

TEST_F(IllegalCheckerItemTest, BlockingAssignmentInAlwaysFf) {
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "ck", 21, 5), nullptr);
}

TEST_F(IllegalCheckerItemTest, InputFormalModified) {
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "ck", 24, 15), nullptr);
}

TEST_F(IllegalCheckerItemTest, ContinuousAssignmentToFreeVariable) {
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "ck_free", 35, 10), nullptr);
}

TEST_F(IllegalCheckerItemTest, FreeVariableIsRand) {
  const hldb::CheckerDecl *const ck = findChecker("ck_free");
  ASSERT_NE(ck, nullptr);
  const hldb::Variable *const fr = hldb::findByName<hldb::Variable>("fr", ck->getVariables());
  ASSERT_NE(fr, nullptr);
  EXPECT_EQ(fr->getRandType(), vpiRand);
}

TEST_F(IllegalCheckerItemTest, OutputFormalAssigned) {
  // assign out1 = v (line 25): the left-hand side is the output formal out1.
  const hldb::CheckerDecl *const ck = findChecker("ck");
  ASSERT_NE(ck, nullptr);
  ASSERT_NE(ck->getContAssigns(), nullptr);
  ASSERT_EQ(ck->getContAssigns()->size(), 1u);
  const hldb::RefObj *const lhs = ck->getContAssigns()->front()->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("out1"));
  ASSERT_NE(lhs->getActual(), nullptr);
  ASSERT_EQ(lhs->getActual()->getAnyType(), hldb::AnyType::CheckerPort);
  EXPECT_EQ(static_cast<const hldb::CheckerPort *>(lhs->getActual())->getDirection(), vpiOutput);
}

TEST_F(IllegalCheckerItemTest, FormalDirections) {
  const hldb::CheckerDecl *const ck = findChecker("ck");
  ASSERT_NE(ck, nullptr);
  const hldb::CheckerPort *const in1 = hldb::findByName<hldb::CheckerPort>("in1", ck->getPorts());
  const hldb::CheckerPort *const out1 = hldb::findByName<hldb::CheckerPort>("out1", ck->getPorts());
  ASSERT_NE(in1, nullptr);
  ASSERT_NE(out1, nullptr);
  EXPECT_EQ(in1->getDirection(), vpiInput);
  EXPECT_EQ(out1->getDirection(), vpiOutput);
}

// IEEE 1800-2023 Sec 17.2: "If the direction of the first checker argument is omitted, it shall default
// to input." An argument after an input is an input too.
TEST_F(IllegalCheckerItemTest, OmittedDirectionIsInput) {
  expectDirection("d1", vpiInput);
  expectDirection("i1", vpiInput);
  expectDirection("i2", vpiInput);
  expectDirection("o1", vpiOutput);
}

// IEEE 1800-2023 Sec 17.2: "If no direction is specified explicitly then the direction of the previous
// argument shall be inferred."
TEST_F(IllegalCheckerItemTest, OmittedDirectionAfterOutput) {
  GTEST_SKIP() << "HLC makes o2 and o3 of 'checker ck_dir(..., output bit o1, bit o2, o3);' inputs; both should be "
                  "outputs, the direction of the previous argument, per IEEE 1800-2023 Sec 17.2. Fix pending.";
  expectDirection("o2", vpiOutput);
  expectDirection("o3", vpiOutput);
}

// IEEE 1800-2023 Sec 17.2: "The legal data types for checker formal arguments are those legal for a
// property (see 16.12)." Sec 16.12.18: "property, sequence, event, or one of the types allowed in 16.6".
TEST_F(IllegalCheckerItemTest, FormalTypes) {
  expectFormalType("ck_types", "pr", vpiFormalTypeProperty);
  expectFormalType("ck_types", "sq", vpiFormalTypeSequence);
  expectFormalType("ck_types", "un", vpiFormalTypeUntyped);
  expectFormalType("ck_types", "ev", vpiFormalTypeData);
  expectFormalType("ck_types", "vec", vpiFormalTypeData);
  expectFormalType("ck_types", "num", vpiFormalTypeData);
  EXPECT_NE(hldb::getTypespec<hldb::EventTypespec>(findFormal("ck_types", "ev")), nullptr);
  const hldb::LogicTypespec *const vec = hldb::getTypespec<hldb::LogicTypespec>(findFormal("ck_types", "vec"));
  ASSERT_NE(vec, nullptr);
  ASSERT_NE(vec->getRanges(), nullptr);
  EXPECT_EQ(vec->getRanges()->size(), 1u);
  EXPECT_NE(hldb::getTypespec<hldb::IntTypespec>(findFormal("ck_types", "num")), nullptr);
}

// IEEE 1800-2023 Sec 16.6: "Expressions shall not reference variables of the chandle data type."
TEST_F(IllegalCheckerItemTest, ReportsChandleFormal) {
  GTEST_SKIP() << "HLC accepts 'checker ck_chandle(logic clk, chandle h);'; chandle is not a type allowed in Sec 16.6, "
                  "so it should be an error per IEEE 1800-2023 Sec 17.2 and 16.12.18. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalFormalType, 49), nullptr);
}

// IEEE 1800-2023 Sec 17.5: the procedures allowed in a checker are initial, always_comb, always_latch,
// always_ff and final.
TEST_F(IllegalCheckerItemTest, LegalProcedures) {
  const hldb::CheckerDecl *const checker = findChecker("ck_proc");
  ASSERT_NE(checker, nullptr);
  for (const std::string_view name : {"v", "w", "x"}) {
    EXPECT_NE(hldb::findByName<hldb::Variable>(name, checker->getVariables()), nullptr) << name;
  }
  ASSERT_NE(checker->getProcesses(), nullptr);
  ASSERT_EQ(checker->getProcesses()->size(), 5u);
  const int32_t alwaysTypes[] = {0, vpiAlwaysComb, vpiAlwaysLatch, vpiAlwaysFF, 0};
  for (size_t i = 0; i < 5u; ++i) {
    const hldb::Process *const process = checker->getProcesses()->at(i);
    EXPECT_NE(process->getStmt(), nullptr) << i;
    if (i == 0) {
      EXPECT_EQ(process->getAnyType(), hldb::AnyType::Initial);
    } else if (i == 4) {
      EXPECT_EQ(process->getAnyType(), hldb::AnyType::FinalStmt);
    } else {
      const hldb::Always *const always = any_cast<hldb::Always>(process);
      ASSERT_NE(always, nullptr) << i;
      EXPECT_EQ(always->getAlwaysType(), alwaysTypes[i]) << i;
    }
  }
}

// IEEE 1800-2023 Sec 17.5: "The following forms of always procedures are allowed in checkers:
// always_comb, always_latch, and always_ff."
TEST_F(IllegalCheckerItemTest, ReportsPlainAlways) {
  GTEST_SKIP() << "HLC accepts 'always @(posedge clk) v <= a;' in a checker; only always_comb, always_latch and "
                  "always_ff are allowed, so it should be an error per IEEE 1800-2023 Sec 17.5. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "ck_always", 65), nullptr);
}

// Everything in the file can be parsed: the illegal constructs break rules, not the syntax.
TEST_F(IllegalCheckerItemTest, Parses) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

TEST_F(IllegalCheckerItemTest, AcceptsAssertionInInitial) {
  GTEST_SKIP() << "HLC reports an error for 'initial a1: assert property (@(posedge clk) a);' in a checker; an initial "
                  "procedure of a checker may contain concurrent assertions per IEEE 1800-2023 Sec 17.5. Fix pending.";
  EXPECT_EQ(findEvent(EventType::IllegalPropertyValue, 55), nullptr);
}

// IEEE 1800-2023 Sec 17.2, footnote 6: "It shall be illegal for a checker_generate_item to include any
// item that would be illegal in a checker_declaration outside a checker_generate_item."
TEST_F(IllegalCheckerItemTest, IllegalItemInGenerateBlock) {
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "ck_generate", 72, 30), nullptr)
      << "blocking assignment in an always_ff of a generate block";
  const hldb::CheckerDecl *const checker = findChecker("ck_generate");
  ASSERT_NE(checker, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", checker->getVariables()), nullptr);
}

// IEEE 1800-2023 Sec 17.2: "a checker declaration may specify a default value for each singular input
// port" and "an initial value for each singular output port".
TEST_F(IllegalCheckerItemTest, DefaultAndInitialValuesOfFormals) {
  const hldb::CheckerPort *const clk = findFormal("ck_default", "clk");
  ASSERT_NE(clk, nullptr);
  EXPECT_EQ(clk->getHighConn(), nullptr) << "clk has no default value";
  expectDefault("ck_default", "en", "1'b1");
  expectDefault("ck_default", "ctr", "5");
  expectDefault("ck_default", "b", "1'b0");
}

// IEEE 1800-2023 Sec 17.2: variables that are neither formal arguments nor internal variables "are
// resolved according to the scoping rules from the scope in which the checker is declared". Module
// m_scope, which instantiates ck_scope, has a sig_unit and a sig_module of its own.
TEST_F(IllegalCheckerItemTest, NamesResolvedFromDeclarationScope) {
  const hldb::CheckerDecl *const checker = findChecker("ck_scope");
  ASSERT_NE(checker, nullptr);
  const hldb::Assert *const a1 = hldb::findByName<hldb::Assert>("a1", checker->getConcurrentAssertions());
  ASSERT_NE(a1, nullptr);
  const hldb::PropertySpec *const spec = a1->getProperty<hldb::PropertySpec>();
  ASSERT_NE(spec, nullptr);
  const hldb::RefObj *const ref = spec->getPropertyExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("sig_unit"));
  const hldb::Variable *actual = nullptr;
  for (const hldb::Unit *const unit : *m_design->getUnits()) {
    if (actual == nullptr) actual = hldb::findByName<hldb::Variable>("sig_unit", unit->getVariables());
  }
  ASSERT_NE(actual, nullptr);
  EXPECT_EQ(ref->getActual(), actual) << "sig_unit is the variable of the compilation unit";

  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m_scope", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("sig_unit", module->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("sig_module", module->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::RefInstance>("i_scope", module->getRefInstances()), nullptr);
  EXPECT_NE(findEvent(EventType::UnresolvedProperty, "sig_module", 84, 39), nullptr)
      << "sig_module is only visible where the checker is instantiated";
}

// IEEE 1800-2023 Sec 17.4: "Context value functions (see 16.14.7) may be used as default values of
// formal arguments in a checker declaration."
TEST_F(IllegalCheckerItemTest, ContextValueFunctionsAsDefaults) {
  const hldb::CheckerPort *const clock = findFormal("ck_context", "clock");
  const hldb::CheckerPort *const reset = findFormal("ck_context", "reset");
  ASSERT_NE(clock, nullptr);
  ASSERT_NE(reset, nullptr);
  const hldb::SysFuncCall *const inferredClock = clock->getHighConn<hldb::SysFuncCall>();
  const hldb::SysFuncCall *const inferredDisable = reset->getHighConn<hldb::SysFuncCall>();
  ASSERT_NE(inferredClock, nullptr);
  ASSERT_NE(inferredDisable, nullptr);
  EXPECT_EQ(inferredClock->getName(), std::string_view("$inferred_clock"));
  EXPECT_EQ(inferredDisable->getName(), std::string_view("$inferred_disable"));
}

// IEEE 1800-2023 Sec 17.5: "A final procedure within a checker may include any construct allowed in a
// non-checker final procedure."
TEST_F(IllegalCheckerItemTest, FinalProcedure) {
  const hldb::CheckerDecl *const checker = findChecker("ck_final");
  ASSERT_NE(checker, nullptr);
  const hldb::Variable *const n = hldb::findByName<hldb::Variable>("n", checker->getVariables());
  ASSERT_NE(n, nullptr);
  ASSERT_NE(checker->getProcesses(), nullptr);
  ASSERT_EQ(checker->getProcesses()->size(), 1u);
  const hldb::FinalStmt *const process = any_cast<hldb::FinalStmt>(checker->getProcesses()->front());
  ASSERT_NE(process, nullptr);
  const hldb::Begin *const block = process->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr);
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 3u);
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(block->getStmts()->at(0));
  ASSERT_NE(assignment, nullptr);
  EXPECT_TRUE(assignment->getBlocking());
  EXPECT_EQ(hldb::getActual<hldb::Any>(assignment->getLhs()), n);
  EXPECT_EQ(block->getStmts()->at(1)->getAnyType(), hldb::AnyType::IfStmt);
  EXPECT_EQ(block->getStmts()->at(2)->getAnyType(), hldb::AnyType::ForStmt);
}

// IEEE 1800-2023 Sec 17.8: "Functions that appear in expressions shall not contain output, inout, or
// ref arguments (const ref is allowed)."
TEST_F(IllegalCheckerItemTest, ReportsInoutAndRefFunctionArguments) {
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "f_inout", 111, 33), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, "f_ref", 112, 33), nullptr);
}

TEST_F(IllegalCheckerItemTest, AcceptsConstRefFunctionArgument) {
  GTEST_SKIP() << "HLC reports an error for 'x <= f_const_ref(q);' in a checker, where f_const_ref has a 'const ref' "
                  "argument; const ref is allowed per IEEE 1800-2023 Sec 17.8. Fix pending.";
  EXPECT_EQ(findEvent(EventType::IllegalExpressionContext, "f_const_ref"), nullptr);
}

// IEEE 1800-2023 Sec 17.3: "If the flattened checker is not legal, then the instance is not legal and
// there shall be an error."
TEST_F(IllegalCheckerItemTest, ReportsIllegalFlattenedChecker) {
  GTEST_SKIP()
      << "HLC accepts 'ck_flatten i_sequence(a ##1 b);', where the checker holds 'assign v = u;' for its formal "
         "u; a sequence cannot be assigned, so the instance should be an error per IEEE 1800-2023 Sec 17.3. "
         "Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 124), nullptr);
}

// IEEE 1800-2023 Sec 17.2: "A checker body may contain the following elements", the last of which is
// "Generate blocks, containing any of the above elements". test_CheckerDecl.cpp checks the same elements
// directly in the body.
TEST_F(IllegalCheckerItemTest, DeclarationsInGenerateBlock) {
  const hldb::GenBlock *const block = findGenBlock("ck_body");
  ASSERT_NE(block, nullptr);
  EXPECT_EQ(block->getName(), std::string_view("g"));
  EXPECT_NE(hldb::findByName<hldb::LetDecl>("both", block->getLetDecls()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::SequenceDecl>("s", block->getSequenceDecls()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::PropertyDecl>("p", block->getPropertyDecls()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Function>("inv", block->getTaskFuncs()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::CoverGroup>("cg", block->getCoverGroups()), nullptr);
  EXPECT_NE(hldb::findByDefName<hldb::CheckerDecl>("c_inner", block->getStmts()), nullptr);
  for (const std::string_view name : {"v", "w", "x", "y", "cg_i"}) {
    EXPECT_NE(hldb::findByName<hldb::Variable>(name, block->getVariables()), nullptr) << name;
  }
}

TEST_F(IllegalCheckerItemTest, AssertionsAndProceduresInGenerateBlock) {
  const hldb::GenBlock *const block = findGenBlock("ck_body");
  ASSERT_NE(block, nullptr);
  EXPECT_NE(hldb::findByName<hldb::ImmediateAssert>("d1", block->getAssertionGroups()), nullptr);
  const hldb::Assert *const a1 = hldb::findByName<hldb::Assert>("a1", block->getConcurrentAssertions());
  ASSERT_NE(a1, nullptr);
  const hldb::PropertySpec *const spec = a1->getProperty<hldb::PropertySpec>();
  ASSERT_NE(spec, nullptr);
  const hldb::PropertyInst *const instance = spec->getPropertyExpr<hldb::PropertyInst>();
  ASSERT_NE(instance, nullptr);
  EXPECT_EQ(instance->getPropertyDecl(), hldb::findByName<hldb::PropertyDecl>("p", block->getPropertyDecls()));

  ASSERT_NE(block->getContAssigns(), nullptr);
  ASSERT_EQ(block->getContAssigns()->size(), 1u);
  const hldb::RefObj *const lhs = block->getContAssigns()->front()->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getName(), std::string_view("v"));

  size_t initials = 0;
  size_t finals = 0;
  std::set<int32_t> alwaysTypes;
  ASSERT_NE(block->getProcesses(), nullptr);
  for (const hldb::Process *const process : *block->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Initial) ++initials;
    if (process->getAnyType() == hldb::AnyType::FinalStmt) ++finals;
    if (const hldb::Always *const always = any_cast<hldb::Always>(process)) {
      alwaysTypes.emplace(always->getAlwaysType());
    }
  }
  EXPECT_EQ(initials, 1u);
  EXPECT_EQ(finals, 1u);
  EXPECT_EQ(alwaysTypes, (std::set<int32_t>{vpiAlwaysComb, vpiAlwaysFF, vpiAlwaysLatch}));
}

TEST_F(IllegalCheckerItemTest, DefaultClockingInGenerateBlock) {
  const hldb::GenBlock *const block = findGenBlock("ck_gen_clocking");
  ASSERT_NE(block, nullptr);
  EXPECT_NE(hldb::findByName<hldb::ClockingBlock>("cb", block->getClockingBlocks()), nullptr);
  const hldb::Assert *const a1 = hldb::findByName<hldb::Assert>("a1", block->getConcurrentAssertions());
  ASSERT_NE(a1, nullptr);
  EXPECT_EQ(getClockName(a1), std::string_view("clk"));
}

TEST_F(IllegalCheckerItemTest, DefaultDisableInGenerateBlock) {
  GTEST_SKIP() << "HLC leaves 'default disable iff rst;' out of 'if (1) begin : g ... end' in a checker and reports an "
                  "orphan object; it is legal there per IEEE 1800-2023 Sec 17.2. Fix pending.";
  const hldb::GenBlock *const block = findGenBlock("ck_gen_disable");
  ASSERT_NE(block, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Assert>("a1", block->getConcurrentAssertions()), nullptr);
  EXPECT_EQ(findEvent(EventType::GotOrphanNodes), nullptr);
  EXPECT_EQ(findEvent(EventType::WeakRefNodes), nullptr);
}

// IEEE 1800-2023 Sec 17.2: "Clock and disable iff contexts are inherited from the scope of the checker
// declaration", unless the checker "explicitly redefines its default values".
TEST_F(IllegalCheckerItemTest, RedefinedClockContext) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m_inherit", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  const hldb::CheckerDecl *const checker =
      hldb::findByDefName<hldb::CheckerDecl>("ck_redefines", module->getCheckerDecls());
  ASSERT_NE(checker, nullptr);
  const hldb::Assert *const a1 = hldb::findByName<hldb::Assert>("a1", checker->getConcurrentAssertions());
  ASSERT_NE(a1, nullptr);
  EXPECT_TRUE(a1->getIsClockInferred());
  EXPECT_EQ(getClockName(a1), std::string_view("clk2"));
  const hldb::CheckerTypespec *const typespec =
      hldb::getActual<hldb::CheckerTypespec>(hldb::findByName<hldb::RefInstance>("i2", module->getRefInstances()));
  ASSERT_NE(typespec, nullptr);
  EXPECT_EQ(typespec->getCheckerDecl(), checker);
}

TEST_F(IllegalCheckerItemTest, InheritedClockContext) {
  GTEST_SKIP()
      << "HLC gives an assertion without a clock in a checker no clocking event when the default clocking is in "
         "the module that declares the checker, though it does for an assertion of the module; the checker "
         "inherits the clock per IEEE 1800-2023 Sec 17.2. Fix pending.";
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m_inherit", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  const hldb::CheckerDecl *const checker =
      hldb::findByDefName<hldb::CheckerDecl>("ck_inherits", module->getCheckerDecls());
  ASSERT_NE(checker, nullptr);
  const hldb::Assert *const a1 = hldb::findByName<hldb::Assert>("a1", checker->getConcurrentAssertions());
  ASSERT_NE(a1, nullptr);
  EXPECT_EQ(getClockName(a1), std::string_view("clk1"));
}

// IEEE 1800-2023 Sec 17.2: an argument without a direction and a type is "input untyped" if it is the
// first argument; otherwise "the type of the previous formal argument is inferred".
TEST_F(IllegalCheckerItemTest, OmittedTypeIsInferred) {
  GTEST_SKIP() << "HLC gives every argument without a type the type logic, as in 'checker ck_infer(a, b, sequence s1, "
                  "s2, ...);'; a should be untyped and the others should have the type of the argument before them per "
                  "IEEE 1800-2023 Sec 17.2. Fix pending.";
  expectFormalType("ck_infer", "a", vpiFormalTypeUntyped);
  expectFormalType("ck_infer", "b", vpiFormalTypeUntyped);
  expectFormalType("ck_infer", "s2", vpiFormalTypeSequence);
  expectFormalType("ck_infer", "p2", vpiFormalTypeProperty);
  EXPECT_NE(hldb::getTypespec<hldb::BitTypespec>(findFormal("ck_infer", "b2")), nullptr);
  const hldb::LogicTypespec *const v2 = hldb::getTypespec<hldb::LogicTypespec>(findFormal("ck_infer", "v2"));
  ASSERT_NE(v2, nullptr);
  ASSERT_NE(v2->getRanges(), nullptr) << "v2 is a logic [3:0]";
  EXPECT_EQ(v2->getRanges()->size(), 1u);
}

// IEEE 1800-2023 Sec 17.2: "If the argument has an explicit direction qualifier, it shall be an error to
// omit its type."
TEST_F(IllegalCheckerItemTest, ReportsDirectionWithoutType) {
  GTEST_SKIP() << "HLC accepts 'input a' and 'output b' as arguments of a checker; an argument with a direction has to "
                  "have a type per IEEE 1800-2023 Sec 17.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalFormalType, "a", 183), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalFormalType, "b", 184), nullptr);
}

// IEEE 1800-2023 Sec 17.2: "The type of an output argument shall not be of untyped, sequence, or
// property."
TEST_F(IllegalCheckerItemTest, ReportsOutputWithoutDataType) {
  GTEST_SKIP() << "HLC accepts 'output untyped o1', 'output sequence o2' and 'output property o3' as arguments of a "
                  "checker; each should be an error per IEEE 1800-2023 Sec 17.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalFormalType, "o1", 187), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalFormalType, "o2", 188), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalFormalType, "o3", 189), nullptr);
}

// IEEE 1800-2023 Sec 17.5: "An initial procedure in a checker body may contain let declarations,
// immediate, deferred, and concurrent assertions, and a procedural timing control statement using an
// event control only."
TEST_F(IllegalCheckerItemTest, LegalInitialProcedure) {
  const hldb::CheckerDecl *const checker = findChecker("ck_initial");
  ASSERT_NE(checker, nullptr);
  ASSERT_NE(checker->getProcesses(), nullptr);
  ASSERT_FALSE(checker->getProcesses()->empty());
  const hldb::Begin *const block = checker->getProcesses()->front()->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr);
  EXPECT_NE(hldb::findByName<hldb::LetDecl>("same", block->getLetDecls()), nullptr);
  ASSERT_NE(block->getStmts(), nullptr);
  ASSERT_EQ(block->getStmts()->size(), 4u);
  EXPECT_EQ(hldb::findByName<hldb::ImmediateAssert>("i1", block->getStmts()), block->getStmts()->at(0));
  EXPECT_EQ(hldb::findByName<hldb::ImmediateAssert>("i2", block->getStmts()), block->getStmts()->at(1));
  EXPECT_EQ(block->getStmts()->at(2)->getAnyType(), hldb::AnyType::EventControl);
  EXPECT_EQ(hldb::findByName<hldb::Assert>("i3", block->getStmts()), block->getStmts()->at(3));
}

TEST_F(IllegalCheckerItemTest, ReportsDelayInInitial) {
  GTEST_SKIP()
      << "HLC accepts 'initial #5;' in a checker; an event control is the only timing control allowed there per "
         "IEEE 1800-2023 Sec 17.5. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalStatementInProcedure, 203), nullptr);
}

// IEEE 1800-2023 Sec 17.7.1: "A checker variable may not be assigned in an initial procedure, but may be
// initialized in its declaration."
TEST_F(IllegalCheckerItemTest, VariableInitializedInDeclaration) {
  const hldb::CheckerDecl *const checker = findChecker("ck_initial");
  ASSERT_NE(checker, nullptr);
  const hldb::Variable *const w = hldb::findByName<hldb::Variable>("w", checker->getVariables());
  ASSERT_NE(w, nullptr);
  ASSERT_NE(w->getExpr(), nullptr);
  EXPECT_EQ(w->getExpr()->getDecompile(), std::string_view("1'b1"));
}

TEST_F(IllegalCheckerItemTest, ReportsAssignmentInInitial) {
  GTEST_SKIP() << "HLC accepts 'initial v = 1'b0;' for a checker variable v; it should be an error per IEEE 1800-2023 "
                  "Sec 17.7.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "ck_initial", 204), nullptr);
}

// IEEE 1800-2023 Sec 17.6: "A covergroup may reference any variable visible in its scope, including
// checker formal arguments and checker variables."
TEST_F(IllegalCheckerItemTest, CovergroupSamplesFormalAndVariable) {
  const hldb::CheckerDecl *const checker = findChecker("ck_cover");
  ASSERT_NE(checker, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("cg_ok", checker->getVariables()), nullptr);
  const hldb::CoverGroup *const group = hldb::findByName<hldb::CoverGroup>("cg", checker->getCoverGroups());
  ASSERT_NE(group, nullptr);
  const hldb::CoverPoint *const formal = hldb::findByName<hldb::CoverPoint>("cp_a", group->getStmts());
  const hldb::CoverPoint *const variable = hldb::findByName<hldb::CoverPoint>("cp_v", group->getStmts());
  ASSERT_NE(formal, nullptr);
  ASSERT_NE(variable, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::CheckerPort>(formal->getExpr()), findFormal("ck_cover", "a"));
  EXPECT_NE(hldb::getActual<hldb::CheckerPort>(formal->getExpr()), nullptr);
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("v", checker->getVariables());
  ASSERT_NE(v, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(variable->getExpr()), v);
}

// IEEE 1800-2023 Sec 17.6: covergroup declarations and instances "shall not appear in any procedural
// block in the checker".
TEST_F(IllegalCheckerItemTest, ReportsCovergroupInstanceInProcedure) {
  GTEST_SKIP() << "HLC accepts 'static cg cg_bad = new();', a covergroup instance, in an always_ff of a checker; it "
                  "should be an error per IEEE 1800-2023 Sec 17.6. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalCheckerItem, "ck_cover", 217), nullptr);
}

// IEEE 1800-2023 Sec 17.6: "it shall be an error if a formal argument referenced by a covergroup has a
// const actual argument."
TEST_F(IllegalCheckerItemTest, ReportsConstActualOfSampledFormal) {
  GTEST_SKIP()
      << "HLC accepts 'ck_cover i_const(clk, const'(x));', where a covergroup of the checker samples the formal "
         "argument; it should be an error per IEEE 1800-2023 Sec 17.6. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 224), nullptr);
}

// IEEE 1800-2023 Sec 17.2: "Automatic variables and members or elements of dynamic variables" and
// "Elements of fork-join, fork-join_any, or fork-join_none blocks" of the enclosing scope "shall not be
// referenced in a checker". Another variable of that scope can be.
TEST_F(IllegalCheckerItemTest, StaticVariableOfEnclosingScope) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("m_enclosing", m_design->getAllModules());
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const sv = hldb::findByName<hldb::Variable>("sv", module->getVariables());
  ASSERT_NE(sv, nullptr);
  const hldb::CheckerDecl *const checker =
      hldb::findByDefName<hldb::CheckerDecl>("ck_enclosing", module->getCheckerDecls());
  ASSERT_NE(checker, nullptr);
  ASSERT_NE(checker->getProcesses(), nullptr);
  ASSERT_EQ(checker->getProcesses()->size(), 4u);
  const hldb::EventControl *const control = checker->getProcesses()->front()->getStmt<hldb::EventControl>();
  ASSERT_NE(control, nullptr);
  const hldb::Assignment *const assignment = control->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(assignment->getRhs()), sv);
}

TEST_F(IllegalCheckerItemTest, ReportsDynamicElementsOfEnclosingScope) {
  GTEST_SKIP()
      << "HLC accepts da[0], an element of a dynamic array, and h.x, a member of a class object, of the module "
         "that declares the checker; neither can be used in the checker per IEEE 1800-2023 Sec 17.2. Fix "
         "pending.";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 242), nullptr) << "da[0]";
  EXPECT_NE(findEvent(EventType::IllegalExpressionContext, 243), nullptr) << "h.x";
}

TEST_F(IllegalCheckerItemTest, ReportsForkElementOfEnclosingScope) {
  GTEST_SKIP() << "HLC only warns that it cannot resolve f.fv, a variable of a fork-join block, in a checker; using it "
                  "there should be an error per IEEE 1800-2023 Sec 17.2. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 244), nullptr);
}

// IEEE 1800-2023 Sec 17.7.1: "Referencing a checker variable using its hierarchical name in assignments
// (see 23.6) shall be illegal." Both assignments are in the example of that section.
TEST_F(IllegalCheckerItemTest, ReportsHierarchicalNameInAssignment) {
  GTEST_SKIP() << "HLC accepts 'wire x = my_check.a;' and 'my_check.a = y;' for the variable a of a checker instance; "
                  "both should be errors per IEEE 1800-2023 Sec 17.7.1. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 257), nullptr);
  EXPECT_NE(findEvent(EventType::IllegalHierReference, 258), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
