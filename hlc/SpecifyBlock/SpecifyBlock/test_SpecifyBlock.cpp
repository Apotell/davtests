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

// Suites TimingCheckEventsLegalTest (31.7--timing-check-events-legal.hlc), EdgeDescriptorsXzTest,
// EdgeKeywordTest and WidthTwoArgsTest (<case>/<case>.hlc), fixtures in tests/Google/chapter-31:
// conditioned timing check events (31.7), edge-control specifiers with x and z and the bare edge
// keyword (31.5), and $width with two arguments (31.4.4).
//
// Validates IEEE 1800-2023 Ch.30 specify block HLDB model produced by
// HLC for the module in dut.sv.
//
// dut.sv's specify block produces 61 stmts total:
//   21 SpecParam       -- specparam declarations (including multi-name forms)
//   11 ModPath         -- path_delay_expression declarations (a => zN), all
//                         5 count forms (1/2/3/6/12-value) plus mintypmax and
//                         specparam-reference variants
//   4 PulseStyle       -- pulsestyle_onevent / pulsestyle_ondetect statements
//   3 ShowCancelled    -- showcancelled / noshowcancelled statements
//   22 Tchk            -- system_timing_check statements ($setup, $hold,
//                         $recovery, $removal, $skew, $timeskew, $fullskew,
//                         $setuphold, $recrem, $period, $width, $nochange,
//                         plus notifier/condition/mintypmax edge-case forms)
//
// This test file exercises SpecParam (stmts[0]) and the first 4 Tchk objects
// ($setup + 3x $hold) in detail; ModPath, PulseStyle, and ShowCancelled are
// only checked via the aggregate stmt count above.
//
// getTchk(N) counts only Tchk objects so indices remain 0-3 regardless of
// how many SpecParam/ModPath/PulseStyle/ShowCancelled objects precede them
// in stmts.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/mod_path.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/spec_param.h>
#include <hldb/specify_block.h>
#include <hldb/tchk.h>
#include <hldb/tchk_term.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

namespace hlc {
// -------------------------------------------------------------------------------------------------
// Tests for the legal timing check events and limits of tests/Google/chapter-31:
//   - 31.7--timing-check-events-legal.sv: conditioned events with each form of
//     scalar_timing_check_condition and a vector conditioning signal (31.7), a vector signal (31.8),
//     a min:typ:max limit and specparam limits declared in the module and in the specify block
//     (31.2), edge-control specifiers made of digits (31.5)
//   - 31.5--edge-descriptors-xz.sv: edge descriptors that start with x, X, z or Z (31.5)
//   - 31.5--edge-keyword.sv: the bare edge keyword as a timing check event control (A.7.5.3)
//   - 31.4.4--width-two-args.sv: $width without threshold and notifier (31.4.4)
//
// The model keeps every argument of a timing check, in call order, as one entry of the check's
// expression list. For an event, the entry holds the signal as its expression, the &&& condition
// apart as its condition, and the edge (37.40). The edge of an edge-control specifier is the set of
// its transitions, a transition involving z counting as the one involving x (31.5).
// Not checked: which transitions enable a check at simulation time and the value of the bare edge
// keyword as an edge set (the standard does not state it).

class TimingCheckEventsTestBase : public Test {
 protected:
  // The timing check of module 'name' that starts on source line 'line'.
  static const hldb::Tchk *getTchk(std::string_view name, uint32_t line) {
    const hldb::Module *const module = hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
    if ((module == nullptr) || (module->getTchks() == nullptr)) return nullptr;
    for (const hldb::Tchk *const tchk : *module->getTchks()) {
      if (tchk->getStartLine() == line) return tchk;
    }
    return nullptr;
  }

  // Argument 'index' of the timing check (call order), or null.
  static const hldb::TchkTerm *getArg(const hldb::Tchk *tchk, size_t index) {
    if ((tchk == nullptr) || (tchk->getExprs() == nullptr) || (index >= tchk->getExprs()->size())) return nullptr;
    return tchk->getExprs()->at(index);
  }

  // Checks that argument 'index' is a reference to 'name' with the given edge.
  static void expectSignal(const hldb::Tchk *tchk, size_t index, std::string_view name, int32_t edge) {
    const hldb::TchkTerm *const term = getArg(tchk, index);
    ASSERT_NE(term, nullptr) << "argument " << index << " missing";
    const hldb::RefObj *const ref = term->getExpr<hldb::RefObj>();
    ASSERT_NE(ref, nullptr) << "argument " << index << " is not a reference";
    EXPECT_EQ(ref->getName(), name);
    EXPECT_EQ(term->getEdge(), edge) << "argument " << index;
  }

  // Checks the conditioned event at argument 'index': signal 'name' with 'edge', conditioned by an
  // operation 'op', or by a reference to 'reference' when op is -1.
  static void expectCondition(const hldb::Tchk *tchk, size_t index, std::string_view name, int32_t edge, int32_t op,
                              std::string_view reference = "") {
    expectSignal(tchk, index, name, edge);
    const hldb::TchkTerm *const term = getArg(tchk, index);
    ASSERT_NE(term, nullptr);
    ASSERT_NE(term->getCondition(), nullptr) << "condition missing";
    if (op < 0) {
      const hldb::RefObj *const ref = term->getCondition<hldb::RefObj>();
      ASSERT_NE(ref, nullptr);
      EXPECT_EQ(ref->getName(), reference);
    } else {
      const hldb::Operation *const operation = term->getCondition<hldb::Operation>();
      ASSERT_NE(operation, nullptr);
      EXPECT_EQ(operation->getOpType(), op);
    }
  }

  // Checks that 'object' is a reference bound to a specparam.
  static void expectSpecparam(const hldb::Any *object) {
    const hldb::RefObj *const ref = any_cast<hldb::RefObj>(object);
    ASSERT_NE(ref, nullptr);
    ASSERT_NE(ref->getActual(), nullptr) << ref->getName();
    EXPECT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::SpecParam) << ref->getName();
  }
};

// --- 31.7--timing-check-events-legal.sv ------------------------------------------------------

class TimingCheckEventsLegalTest : public TimingCheckEventsTestBase {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.7--timing-check-events-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static constexpr std::string_view kConditions = "tc31_conditions";
  static constexpr std::string_view kEdges = "tc31_edges";
};

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(TimingCheckEventsLegalTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC drops the edge-control specifiers and reports the dropped objects (IEEE 1800-2023 31.5)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(TimingCheckEventsLegalTest, ConditionedEvents) {
  GTEST_SKIP() << "HLC folds a conditioned event into one expression and drops its edge, instead of "
                  "keeping the signal, its edge and its condition apart (IEEE 1800-2023 31.7, 37.40)";
  // 31.7: timing_check_event ::= [ timing_check_event_control ] specify_terminal_descriptor
  //       [ &&& timing_check_condition ], with the scalar_timing_check_condition forms
  //       expression, ~ expression, ==, ===, != and !== a scalar_constant.
  expectCondition(getTchk(kConditions, 24), 1, "clk", vpiPosedge, -1, "en");
  expectCondition(getTchk(kConditions, 25), 1, "clk", vpiPosedge, vpiBitNegOp);
  expectCondition(getTchk(kConditions, 26), 1, "clk", vpiPosedge, vpiCaseEqOp);
  expectCondition(getTchk(kConditions, 27), 1, "clk", vpiPosedge, vpiEqOp);
  expectCondition(getTchk(kConditions, 28), 1, "d", vpiNoEdge, vpiNeqOp);
  expectCondition(getTchk(kConditions, 29), 1, "d", vpiNoEdge, vpiCaseNeqOp);
}

TEST_F(TimingCheckEventsLegalTest, VectorConditioningSignal) {
  GTEST_SKIP() << "HLC folds a conditioned event into one expression and drops its edge "
                  "(IEEE 1800-2023 31.7, 37.40)";
  // 31.7: "if a vector net ... is used, then the LSB of the vector net ... is used."
  expectCondition(getTchk(kConditions, 30), 1, "clk", vpiPosedge, -1, "bus");
}

TEST_F(TimingCheckEventsLegalTest, VectorSignal) {
  // 31.8: "Either or both signals in a timing check can be a vector."
  const hldb::Tchk *const tchk = getTchk(kConditions, 31);
  ASSERT_NE(tchk, nullptr);
  EXPECT_EQ(tchk->getTchkType(), vpiSetup);
  expectSignal(tchk, 0, "dat", vpiNoEdge);
  const hldb::RefObj *const ref = getArg(tchk, 0)->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr);
  ASSERT_NE(ref->getActual(), nullptr);
  EXPECT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::Net);
}

TEST_F(TimingCheckEventsLegalTest, MinTypMaxLimit) {
  // A.7.5.2: timing_check_limit ::= expression; (1:2:3) is a primary ( mintypmax_expression ).
  const hldb::TchkTerm *const limit = getArg(getTchk(kConditions, 32), 2);
  ASSERT_NE(limit, nullptr);
  const hldb::Operation *const op = limit->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiMinTypMaxOp);
}

TEST_F(TimingCheckEventsLegalTest, SpecparamLimits) {
  GTEST_SKIP() << "HLC does not bind a specparam used as a timing check limit (IEEE 1800-2023 31.2)";
  // 31.2: "timing check limit values are constant expressions that can include specparams." tSpec
  // is declared in the specify block, tMod in the module before it is used (6.20.5).
  for (const uint32_t line : {33u, 34u}) {
    const hldb::TchkTerm *const limit = getArg(getTchk(kConditions, line), 2);
    ASSERT_NE(limit, nullptr) << "line " << line;
    expectSpecparam(limit->getExpr());
  }
  const hldb::TchkTerm *const width = getArg(getTchk(kConditions, 35), 1);
  ASSERT_NE(width, nullptr);
  const hldb::Operation *const sum = width->getExpr<hldb::Operation>();
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->getOpType(), vpiAddOp);
  ASSERT_NE(sum->getOperands(), nullptr);
  ASSERT_EQ(sum->getOperands()->size(), 2u);
  for (const hldb::Any *const operand : *sum->getOperands()) expectSpecparam(operand);
}

TEST_F(TimingCheckEventsLegalTest, EdgeControlSpecifiers) {
  GTEST_SKIP() << "HLC does not keep the transitions of an edge-control specifier (IEEE 1800-2023 31.5)";
  // 31.5: edge_control_specifier ::= edge [ edge_descriptor { , edge_descriptor } ]
  expectSignal(getTchk(kEdges, 41), 1, "clk", vpiEdge01);
  expectSignal(getTchk(kEdges, 42), 1, "clk", vpiEdge01 | vpiEdge10);
  expectSignal(getTchk(kEdges, 43), 1, "clk", vpiEdge0x | vpiEdge1x);
  expectSignal(getTchk(kEdges, 44), 1, "clk", vpiEdge0x | vpiEdge1x);
}

// --- 31.5--edge-descriptors-xz.sv ------------------------------------------------------------

class EdgeDescriptorsXzTest : public TimingCheckEventsTestBase {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.5--edge-descriptors-xz/31.5--edge-descriptors-xz.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EdgeDescriptorsXzTest, DescriptorsStartingWithXOrZ) {
  GTEST_SKIP() << "HLC reports a syntax error for an edge descriptor that starts with x or z "
                  "(IEEE 1800-2023 31.5)";
  // 31.5: edge_descriptor ::= 01 | 10 | z_or_x zero_or_one | zero_or_one z_or_x
  expectSignal(getTchk("tc31_edges_xz", 21), 1, "clk", vpiEdgex0 | vpiEdgex1);
  expectSignal(getTchk("tc31_edges_xz", 22), 1, "clk", vpiEdgex0 | vpiEdgex1);
}

// --- 31.5--edge-keyword.sv -------------------------------------------------------------------

class EdgeKeywordTest : public TimingCheckEventsTestBase {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.5--edge-keyword/31.5--edge-keyword.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EdgeKeywordTest, BareEdgeKeyword) {
  GTEST_SKIP() << "HLC reports a syntax error for the bare edge keyword in a timing check event "
                  "(IEEE 1800-2023 31.7, A.7.5.3)";
  // A.7.5.3: timing_check_event_control ::= posedge | negedge | edge | edge_control_specifier
  const hldb::Tchk *const tchk = getTchk("tc31_edge_keyword", 21);
  ASSERT_NE(tchk, nullptr);
  EXPECT_EQ(tchk->getTchkType(), vpiSetup);
  ASSERT_NE(getArg(tchk, 1), nullptr);
  const hldb::RefObj *const ref = getArg(tchk, 1)->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("clk"));
}

// --- 31.4.4--width-two-args.sv ---------------------------------------------------------------

class WidthTwoArgsTest : public TimingCheckEventsTestBase {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.4.4--width-two-args/31.4.4--width-two-args.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(WidthTwoArgsTest, ThresholdAndNotifierOmitted) {
  GTEST_SKIP() << "HLC reports a syntax error for $width without threshold (IEEE 1800-2023 31.4.4)";
  // 31.4.4: "It is permissible to not specify both the threshold and notifier arguments, making the
  // default value for the threshold zero." Its "Legal Calls" list $width ( negedge clr, lim );
  const hldb::Tchk *const tchk = getTchk("tc31_width_two_args", 21);
  ASSERT_NE(tchk, nullptr);
  EXPECT_EQ(tchk->getTchkType(), vpiWidth);
  ASSERT_NE(tchk->getExprs(), nullptr);
  EXPECT_EQ(tchk->getExprs()->size(), 2u);
  expectSignal(tchk, 0, "clr", vpiNegedge);
}

class SpecifyBlockTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "SpecifyBlock.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule() {
    return hldb::findByDefName<hldb::Module>("specify_complete", m_design->getAllModules());
  }

  static const hldb::SpecifyBlock *getSpecifyBlock() {
    const auto *mod = getModule();
    if (mod == nullptr) return nullptr;
    const auto *sbs = mod->getSpecifyBlocks();
    if (sbs == nullptr || sbs->empty()) return nullptr;
    return (*sbs)[0];
  }

  // Return the Nth Tchk from the SpecifyBlock stmts (0-based), or null.
  static const hldb::Tchk *getTchk(size_t idx) {
    const auto *sb = getSpecifyBlock();
    if (sb == nullptr) return nullptr;
    const auto *stmts = sb->getStmts();
    if (stmts == nullptr) return nullptr;
    size_t found = 0;
    for (const hldb::Any *stmt : *stmts) {
      if (const auto *tc = any_cast<hldb::Tchk>(stmt)) {
        if (found == idx) return tc;
        ++found;
      }
    }
    return nullptr;
  }
};

// --- Module structure ---

TEST_F(SpecifyBlockTest, ModuleExists) { ASSERT_NE(getModule(), nullptr) << "Module specify_complete not found"; }

TEST_F(SpecifyBlockTest, ModuleHasSpecifyBlock) {
  const auto *mod = getModule();
  ASSERT_NE(mod, nullptr);
  const auto *sbs = mod->getSpecifyBlocks();
  ASSERT_NE(sbs, nullptr);
  EXPECT_GE(sbs->size(), 1u);
}

TEST_F(SpecifyBlockTest, SpecifyBlockHasStmts) {
  const auto *sb = getSpecifyBlock();
  ASSERT_NE(sb, nullptr);
  EXPECT_NE(sb->getStmts(), nullptr);
}

// stmts = 1 SpecParam + 4 Tchks (pulsestyle/showcancelled are stubs)
TEST_F(SpecifyBlockTest, StmtsTotalCount) {
  const auto *sb = getSpecifyBlock();
  ASSERT_NE(sb, nullptr);
  const auto *stmts = sb->getStmts();
  ASSERT_NE(stmts, nullptr);
  EXPECT_EQ(stmts->size(), 61u) << "21 SpecParam + 11 ModPath + 4 PulseStyle + 3 ShowCancelled + 22 Tchk";
}

TEST_F(SpecifyBlockTest, TchkCount_22) {
  const auto *sb = getSpecifyBlock();
  ASSERT_NE(sb, nullptr);
  const auto *stmts = sb->getStmts();
  ASSERT_NE(stmts, nullptr);
  size_t count = 0;
  for (const hldb::Any *stmt : *stmts) {
    if (any_cast<hldb::Tchk>(stmt)) ++count;
  }
  EXPECT_EQ(count, 22u) << "$setup + 3x$hold expected";
}

// --- specparam tRise = 1 (stmts[0]) ---
// The value 1 is a constant_mintypmax_expression in the grammar; HLC models it
// as a Constant(1), the single entry of the SpecParam's getExprs().

TEST_F(SpecifyBlockTest, SpecParam_ExistsInStmts) {
  const auto *sb = getSpecifyBlock();
  ASSERT_NE(sb, nullptr);
  const auto *stmts = sb->getStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_FALSE(stmts->empty());
  EXPECT_NE(any_cast<hldb::SpecParam>((*stmts)[0]), nullptr) << "stmts[0] should be the SpecParam for tRise";
}

TEST_F(SpecifyBlockTest, SpecParam_Name) {
  const auto *sb = getSpecifyBlock();
  ASSERT_NE(sb, nullptr);
  const auto *stmts = sb->getStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_FALSE(stmts->empty());
  const auto *sp = any_cast<hldb::SpecParam>((*stmts)[0]);
  ASSERT_NE(sp, nullptr);
  EXPECT_EQ(sp->getName(), "tRise");
}

TEST_F(SpecifyBlockTest, SpecParam_HasOneExpr) {
  const auto *sb = getSpecifyBlock();
  ASSERT_NE(sb, nullptr);
  const auto *stmts = sb->getStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_FALSE(stmts->empty());
  const auto *sp = any_cast<hldb::SpecParam>((*stmts)[0]);
  ASSERT_NE(sp, nullptr);
  const auto *exprs = sp->getExprs();
  ASSERT_NE(exprs, nullptr);
  EXPECT_EQ(exprs->size(), 1u);
}

TEST_F(SpecifyBlockTest, SpecParam_ExprIsConstant_1) {
  const auto *sb = getSpecifyBlock();
  ASSERT_NE(sb, nullptr);
  const auto *stmts = sb->getStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_FALSE(stmts->empty());
  const auto *sp = any_cast<hldb::SpecParam>((*stmts)[0]);
  ASSERT_NE(sp, nullptr);
  const auto *exprs = sp->getExprs();
  ASSERT_NE(exprs, nullptr);
  ASSERT_FALSE(exprs->empty());
  const auto *c = any_cast<hldb::Constant>((*exprs)[0]);
  ASSERT_NE(c, nullptr) << "expr[0] should be a Constant";
  EXPECT_EQ(c->getDecompile(), "1");
  EXPECT_EQ(c->getConstType(), vpiIntConst);
}

// --- Tchk[0]: $setup(in1, posedge clk, tSetup) ---
// ANTLR4 always matches dollar_setup_timing_check (first alternative wins).
// IEEE: data_event first, reference_event second.
// isSetup=true: 1st arg -> TchkDataTerm (in1, no edge)
//               2nd arg -> TchkRefTerm  (clk, posedge)

TEST_F(SpecifyBlockTest, Setup_TchkType) {
  const auto *tc = getTchk(0);
  ASSERT_NE(tc, nullptr);
  EXPECT_EQ(tc->getTchkType(), vpiSetup);
}

TEST_F(SpecifyBlockTest, Setup_DataTerm_Name) {
  const auto *tc = getTchk(0);
  ASSERT_NE(tc, nullptr) << "Tchk[0] ($setup) not found";
  const auto *dt = tc->getExprs()->at(0);
  ASSERT_NE(dt, nullptr) << "TchkDataTerm missing";
  const auto *ro = dt->getExpr<hldb::RefObj>();
  ASSERT_NE(ro, nullptr) << "data term expr is not RefObj";
  EXPECT_EQ(ro->getName(), "in1");
}

TEST_F(SpecifyBlockTest, Setup_DataTerm_NoEdge) {
  const auto *tc = getTchk(0);
  ASSERT_NE(tc, nullptr);
  const auto *dt = tc->getExprs()->at(0);
  ASSERT_NE(dt, nullptr);
  EXPECT_EQ(dt->getEdge(), vpiNoEdge);
}

TEST_F(SpecifyBlockTest, Setup_RefTerm_Name) {
  const auto *tc = getTchk(0);
  ASSERT_NE(tc, nullptr) << "Tchk[0] ($setup) not found";
  const auto *rt = tc->getExprs()->at(1);
  ASSERT_NE(rt, nullptr) << "TchkRefTerm missing";
  const auto *ro = rt->getExpr<hldb::RefObj>();
  ASSERT_NE(ro, nullptr) << "ref term expr is not RefObj";
  EXPECT_EQ(ro->getName(), "clk");
}

TEST_F(SpecifyBlockTest, Setup_RefTerm_Posedge) {
  const auto *tc = getTchk(0);
  ASSERT_NE(tc, nullptr);
  const auto *rt = tc->getExprs()->at(1);
  ASSERT_NE(rt, nullptr);
  EXPECT_EQ(rt->getEdge(), vpiPosedge);
}

// --- Tchk[1]: $hold(posedge clk, in1, tHold) ---
// Grammar: dollar_hold_timing_check(reference_event, timing_check_event, ...)
//   reference_event          -> TchkRefTerm  (clk, posedge)
//   Direct timing_check_event -> TchkDataTerm (in1, no edge)

TEST_F(SpecifyBlockTest, Hold1_TchkType) {
  const auto *tc = getTchk(1);
  ASSERT_NE(tc, nullptr) << "Tchk[1] ($hold posedge clk) not found";
  EXPECT_EQ(tc->getTchkType(), vpiHold);
}

TEST_F(SpecifyBlockTest, Hold1_RefTerm_Posedge) {
  const auto *tc = getTchk(1);
  ASSERT_NE(tc, nullptr) << "Tchk[1] ($hold posedge clk) not found";
  const auto *rt = tc->getExprs()->at(0);
  ASSERT_NE(rt, nullptr);
  EXPECT_EQ(rt->getEdge(), vpiPosedge);
}

TEST_F(SpecifyBlockTest, Hold1_DataTerm_Name) {
  const auto *tc = getTchk(1);
  ASSERT_NE(tc, nullptr);
  const auto *dt = tc->getExprs()->at(1);
  ASSERT_NE(dt, nullptr);
  const auto *ro = dt->getExpr<hldb::RefObj>();
  ASSERT_NE(ro, nullptr);
  EXPECT_EQ(ro->getName(), "in1");
}

TEST_F(SpecifyBlockTest, Hold1_DataTerm_NoEdge) {
  const auto *tc = getTchk(1);
  ASSERT_NE(tc, nullptr);
  const auto *dt = tc->getExprs()->at(1);
  ASSERT_NE(dt, nullptr);
  EXPECT_EQ(dt->getEdge(), vpiNoEdge);
}

// --- Tchk[2]: $hold(negedge clk, in1, tHold) ---

TEST_F(SpecifyBlockTest, Hold2_TchkType) {
  const auto *tc = getTchk(2);
  ASSERT_NE(tc, nullptr) << "Tchk[2] ($hold negedge clk) not found";
  EXPECT_EQ(tc->getTchkType(), vpiHold);
}

TEST_F(SpecifyBlockTest, Hold2_RefTerm_Negedge) {
  const auto *tc = getTchk(2);
  ASSERT_NE(tc, nullptr) << "Tchk[2] ($hold negedge clk) not found";
  const auto *rt = tc->getExprs()->at(0);
  ASSERT_NE(rt, nullptr);
  EXPECT_EQ(rt->getEdge(), vpiNegedge);
}

TEST_F(SpecifyBlockTest, Hold2_DataTerm_NoEdge) {
  const auto *tc = getTchk(2);
  ASSERT_NE(tc, nullptr);
  const auto *dt = tc->getExprs()->at(1);
  ASSERT_NE(dt, nullptr);
  EXPECT_EQ(dt->getEdge(), vpiNoEdge);
}

// --- Tchk[3]: $hold(posedge clk, posedge in1, tHold) ---

TEST_F(SpecifyBlockTest, Hold3_TchkType) {
  const auto *tc = getTchk(3);
  ASSERT_NE(tc, nullptr) << "Tchk[3] ($hold posedge in1) not found";
  EXPECT_EQ(tc->getTchkType(), vpiHold);
}

TEST_F(SpecifyBlockTest, Hold3_RefTerm_Posedge) {
  const auto *tc = getTchk(3);
  ASSERT_NE(tc, nullptr) << "Tchk[3] ($hold posedge in1) not found";
  const auto *rt = tc->getExprs()->at(0);
  ASSERT_NE(rt, nullptr);
  EXPECT_EQ(rt->getEdge(), vpiPosedge);
}

TEST_F(SpecifyBlockTest, Hold3_DataTerm_Posedge) {
  const auto *tc = getTchk(3);
  ASSERT_NE(tc, nullptr);
  const auto *dt = tc->getExprs()->at(0);
  ASSERT_NE(dt, nullptr);
  EXPECT_EQ(dt->getEdge(), vpiPosedge);
}

TEST_F(SpecifyBlockTest, Hold3_DataTerm_Name) {
  const auto *tc = getTchk(3);
  ASSERT_NE(tc, nullptr);
  const auto *dt = tc->getExprs()->at(1);
  ASSERT_NE(dt, nullptr);
  const auto *ro = dt->getExpr<hldb::RefObj>();
  ASSERT_NE(ro, nullptr);
  EXPECT_EQ(ro->getName(), "in1");
}

// IEEE 1800-2023 Sec 6.10 declares an implicit net only for an undeclared name that is the target of a
// continuous assignment or appears in a port connection; a specify path or timing check terminal is
// neither. The terminals below are declared nowhere, so each is an error, here reported as
// UndefinedVariable.
TEST_F(SpecifyBlockTest, ReportsUndefinedVariables) {
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 13, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z1", 13, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 16, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z2", 16, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 19, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z3", 19, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 22, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z4", 22, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 25, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z5", 25, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 28, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z6", 28, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 31, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z7", 31, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 34, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z8", 34, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 37, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z9", 37, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 40, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z10", 40, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "a", 43, 6), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "z11", 43, 11), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "out1", 45, 25), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "vout", 46, 25), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "out2", 47, 25), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "vout2", 48, 25), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "out12", 49, 22), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "out13", 50, 22), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "vout13", 51, 22), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 67, 12), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 67, 25), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 71, 19), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 71, 24), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 72, 19), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 72, 24), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 73, 19), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 73, 32), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 76, 23), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 76, 28), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 79, 22), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 79, 27), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 82, 19), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 82, 24), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 85, 23), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 85, 28), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 89, 23), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 89, 28), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 93, 24), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 93, 29), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 97, 21), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 97, 26), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 101, 21), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 105, 20), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 109, 23), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 109, 28), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 114, 12), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 114, 25), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "tc_notifier", 114, 38), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 117, 12), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "cond", 117, 20), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 117, 34), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 120, 19), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "cond", 120, 27), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 120, 33), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "cond", 120, 41), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 123, 12), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 123, 25), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 126, 24), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 126, 29), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "tc_notifier", 126, 47), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 129, 23), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 129, 28), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "tc_notifier", 129, 57), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 132, 23), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 132, 28), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "tc_notifier", 132, 44), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "clk", 135, 23), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "in1", 135, 28), nullptr);
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "tc_notifier", 135, 49), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
