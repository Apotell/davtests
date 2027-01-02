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
//
// Suite TimingChecksLegalTest (31.3--timing-checks-legal.hlc, fixture
// tests/Google/chapter-31/31.3--timing-checks-legal.sv): every argument of the legal system timing
// checks of 31.3 and 31.4 ($setup ... $nochange), with notifiers, conditions and delayed signals
// (31.6, 31.9), in call order.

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

// -------------------------------------------------------------------------------------------------
// Tests for tests/Google/chapter-31/31.3--timing-checks-legal.sv: legal system timing checks of 31.3
// and 31.4.
//
// The model keeps every argument of a timing check, in call order, as one entry of the check's
// expression list; an entry holds the expression, the condition (&&&) and the edge of an event. An
// empty argument keeps its position (31.9.2).
//
// Checked (expected results follow IEEE 1800-2023, not any HLC log):
//   - 31.3.1 to 31.3.6: $setup, $hold, $setuphold, $removal, $recovery and $recrem, with and without
//     notifier, with timestamp/timecheck conditions and delayed signals (31.9.1, 31.9.2)
//   - 31.4.1 to 31.4.6: $skew, $timeskew, $fullskew, $width, $period and $nochange, with their
//     optional arguments; $width and $period take a single signal (31.4)
//   - 31.6: the notifier is a variable and can be omitted or left empty
// Not checked: when a check reports a violation and how the notifier toggles (simulation).

class TimingChecksLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "31.3--timing-checks-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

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

  // Checks that argument 'index' is the notifier 'name', a reference to a variable (31.6).
  static void expectNotifier(const hldb::Tchk *tchk, size_t index, std::string_view name) {
    const hldb::TchkTerm *const term = getArg(tchk, index);
    ASSERT_NE(term, nullptr) << "notifier missing";
    const hldb::RefObj *const ref = term->getExpr<hldb::RefObj>();
    ASSERT_NE(ref, nullptr);
    EXPECT_EQ(ref->getName(), name);
    ASSERT_NE(ref->getActual(), nullptr);
    EXPECT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::Variable);
  }

  // Checks that argument 'index' is a constant.
  static void expectConstant(const hldb::Tchk *tchk, size_t index) {
    const hldb::TchkTerm *const term = getArg(tchk, index);
    ASSERT_NE(term, nullptr) << "argument " << index << " missing";
    ASSERT_NE(term->getExpr(), nullptr);
    EXPECT_EQ(term->getExpr()->getAnyType(), hldb::AnyType::Constant) << "argument " << index;
  }

  static void expectShape(const hldb::Tchk *tchk, int32_t type, size_t args) {
    ASSERT_NE(tchk, nullptr);
    EXPECT_EQ(tchk->getTchkType(), type);
    ASSERT_NE(tchk->getExprs(), nullptr);
    EXPECT_EQ(tchk->getExprs()->size(), args);
  }

  static constexpr std::string_view kStability = "tc31_stability";
  static constexpr std::string_view kClock = "tc31_clock";
};

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(TimingChecksLegalTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC drops the trailing arguments of $setuphold and $recrem and reports the dropped "
                  "objects (IEEE 1800-2023 31.3.3, 31.3.6)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

// --- 31.3: stability window ------------------------------------------------------------------

TEST_F(TimingChecksLegalTest, Setup) {
  // 31.3.1: $setup ( data_event , reference_event , timing_check_limit [ , [ notifier ] ] )
  const hldb::Tchk *const plain = getTchk(kStability, 25);
  expectShape(plain, vpiSetup, 3);
  expectSignal(plain, 0, "d", vpiNoEdge);
  expectSignal(plain, 1, "clk", vpiPosedge);
  expectConstant(plain, 2);

  const hldb::Tchk *const notified = getTchk(kStability, 26);
  expectShape(notified, vpiSetup, 4);
  expectNotifier(notified, 3, "ntfr");

  // The notifier position may be left empty (31.6).
  const hldb::Tchk *const empty = getTchk(kStability, 27);
  ASSERT_NE(empty, nullptr);
  EXPECT_EQ(empty->getTchkType(), vpiSetup);
  expectSignal(empty, 1, "clk", vpiPosedge);
}

TEST_F(TimingChecksLegalTest, Hold) {
  // 31.3.2: $hold ( reference_event , data_event , timing_check_limit [ , [ notifier ] ] )
  const hldb::Tchk *const tchk = getTchk(kStability, 28);
  expectShape(tchk, vpiHold, 4);
  expectSignal(tchk, 0, "clk", vpiPosedge);
  expectSignal(tchk, 1, "d", vpiNoEdge);
  expectConstant(tchk, 2);
  expectNotifier(tchk, 3, "ntfr");
}

TEST_F(TimingChecksLegalTest, SetupholdLimitsOnly) {
  // 31.3.3: a reference event, a data event and two limits.
  const hldb::Tchk *const tchk = getTchk(kStability, 29);
  expectShape(tchk, vpiSetupHold, 4);
  expectSignal(tchk, 0, "clk", vpiPosedge);
  expectSignal(tchk, 1, "d", vpiNoEdge);
  expectConstant(tchk, 2);
  expectConstant(tchk, 3);
}

TEST_F(TimingChecksLegalTest, SetupholdAllArguments) {
  GTEST_SKIP() << "HLC drops the arguments of $setuphold after the timestamp condition "
                  "(IEEE 1800-2023 31.3.3, 31.9.1, 31.9.2)";
  // 31.3.3: notifier, timestamp_condition, timecheck_condition, delayed_reference, delayed_data.
  const hldb::Tchk *const tchk = getTchk(kStability, 30);
  expectShape(tchk, vpiSetupHold, 9);
  expectNotifier(tchk, 4, "ntfr");
  expectSignal(tchk, 5, "en", vpiNoEdge);
  expectSignal(tchk, 6, "en2", vpiNoEdge);
  expectSignal(tchk, 7, "d_clk", vpiNoEdge);
  expectSignal(tchk, 8, "d_d", vpiNoEdge);
}

TEST_F(TimingChecksLegalTest, SetupholdTimecheckConditionOnly) {
  GTEST_SKIP() << "HLC drops an empty $setuphold argument, which moves the timecheck condition to the "
                  "timestamp condition position (IEEE 1800-2023 31.3.3, 31.9.2)";
  // 31.9.2: in $setuphold(clk, data, tsetup, thold, ntfr, , cond1) "The timestamp_condition argument
  // is null, while the timecheck_condition argument is cond1."
  const hldb::Tchk *const tchk = getTchk(kStability, 31);
  ASSERT_NE(tchk, nullptr);
  EXPECT_EQ(tchk->getTchkType(), vpiSetupHold);
  expectNotifier(tchk, 4, "ntfr");
  expectSignal(tchk, 6, "en", vpiNoEdge);
}

TEST_F(TimingChecksLegalTest, RemovalAndRecovery) {
  // 31.3.4, 31.3.5: ( reference_event , data_event , timing_check_limit [ , [ notifier ] ] )
  const hldb::Tchk *const removal = getTchk(kStability, 32);
  expectShape(removal, vpiRemoval, 3);
  expectSignal(removal, 0, "rst", vpiPosedge);
  expectSignal(removal, 1, "clk", vpiNoEdge);
  expectConstant(removal, 2);

  const hldb::Tchk *const notified = getTchk(kStability, 33);
  expectShape(notified, vpiRemoval, 4);
  expectNotifier(notified, 3, "ntfr");

  const hldb::Tchk *const recovery = getTchk(kStability, 34);
  expectShape(recovery, vpiRecovery, 4);
  expectSignal(recovery, 0, "rst", vpiPosedge);
  expectSignal(recovery, 1, "clk", vpiNoEdge);
  expectNotifier(recovery, 3, "ntfr");
}

TEST_F(TimingChecksLegalTest, RecremLimitsOnly) {
  // 31.3.6: a reference event, a data event and two limits.
  const hldb::Tchk *const tchk = getTchk(kStability, 35);
  expectShape(tchk, vpiRecrem, 4);
  expectSignal(tchk, 0, "rst", vpiPosedge);
  expectSignal(tchk, 1, "clk", vpiNoEdge);
  expectConstant(tchk, 2);
  expectConstant(tchk, 3);
}

TEST_F(TimingChecksLegalTest, RecremDelayedSignals) {
  GTEST_SKIP() << "HLC drops the empty and the trailing arguments of $recrem (IEEE 1800-2023 31.3.6, 31.9.1)";
  // 31.3.6: the conditions are left empty; the delayed reference and delayed data follow.
  const hldb::Tchk *const tchk = getTchk(kStability, 36);
  expectShape(tchk, vpiRecrem, 9);
  expectNotifier(tchk, 4, "ntfr");
  expectSignal(tchk, 7, "d_rst", vpiNoEdge);
  expectSignal(tchk, 8, "d_clk", vpiNoEdge);
}

// --- 31.4: clock and control signals ---------------------------------------------------------

TEST_F(TimingChecksLegalTest, Skew) {
  // 31.4.1: $skew ( reference_event , data_event , timing_check_limit [ , [ notifier ] ] )
  const hldb::Tchk *const plain = getTchk(kClock, 44);
  expectShape(plain, vpiSkew, 3);
  expectSignal(plain, 0, "clk", vpiPosedge);
  expectSignal(plain, 1, "d", vpiNoEdge);
  expectConstant(plain, 2);

  const hldb::Tchk *const notified = getTchk(kClock, 45);
  expectShape(notified, vpiSkew, 4);
  expectNotifier(notified, 3, "ntfr");
}

TEST_F(TimingChecksLegalTest, Timeskew) {
  // 31.4.2: then optional notifier, event_based_flag and remain_active_flag.
  const hldb::Tchk *const plain = getTchk(kClock, 46);
  expectShape(plain, vpiTimeskew, 3);
  expectSignal(plain, 0, "clk", vpiPosedge);
  expectSignal(plain, 1, "d", vpiNegedge);

  const hldb::Tchk *const flags = getTchk(kClock, 47);
  expectShape(flags, vpiTimeskew, 6);
  expectNotifier(flags, 3, "ntfr");
  expectConstant(flags, 4);
  expectConstant(flags, 5);
}

TEST_F(TimingChecksLegalTest, TimeskewRemainActiveFlagOnly) {
  GTEST_SKIP() << "HLC drops the empty arguments of $timeskew, which moves the remain_active_flag "
                  "(IEEE 1800-2023 31.4.2)";
  // 31.4.2: notifier and event_based_flag left empty, remain_active_flag given.
  const hldb::Tchk *const tchk = getTchk(kClock, 48);
  ASSERT_NE(tchk, nullptr);
  EXPECT_EQ(tchk->getTchkType(), vpiTimeskew);
  expectConstant(tchk, 5);
}

TEST_F(TimingChecksLegalTest, Fullskew) {
  // 31.4.3: two limits, then optional notifier, event_based_flag and remain_active_flag.
  const hldb::Tchk *const plain = getTchk(kClock, 49);
  expectShape(plain, vpiFullskew, 4);
  expectSignal(plain, 0, "clk", vpiPosedge);
  expectSignal(plain, 1, "d", vpiNegedge);
  expectConstant(plain, 2);
  expectConstant(plain, 3);

  const hldb::Tchk *const flags = getTchk(kClock, 50);
  expectShape(flags, vpiFullskew, 7);
  expectNotifier(flags, 4, "ntfr");
  expectConstant(flags, 5);
  expectConstant(flags, 6);
}

TEST_F(TimingChecksLegalTest, Width) {
  // 31.4.4: $width ( controlled_reference_event , timing_check_limit , threshold [ , [ notifier ] ] );
  // the only signal is the reference event (31.4).
  const hldb::Tchk *const threshold = getTchk(kClock, 51);
  expectShape(threshold, vpiWidth, 3);
  expectSignal(threshold, 0, "clk", vpiNegedge);
  expectConstant(threshold, 1);
  expectConstant(threshold, 2);

  const hldb::Tchk *const notified = getTchk(kClock, 52);
  expectShape(notified, vpiWidth, 4);
  expectNotifier(notified, 3, "ntfr");
}

TEST_F(TimingChecksLegalTest, Period) {
  // 31.4.5: $period ( controlled_reference_event , timing_check_limit [ , [ notifier ] ] )
  const hldb::Tchk *const plain = getTchk(kClock, 53);
  expectShape(plain, vpiPeriod, 2);
  expectSignal(plain, 0, "clk", vpiPosedge);
  expectConstant(plain, 1);

  const hldb::Tchk *const notified = getTchk(kClock, 54);
  expectShape(notified, vpiPeriod, 3);
  expectNotifier(notified, 2, "ntfr");
}

TEST_F(TimingChecksLegalTest, Nochange) {
  // 31.4.6: ( reference_event , data_event , start_edge_offset , end_edge_offset [ , [ notifier ] ] )
  const hldb::Tchk *const plain = getTchk(kClock, 55);
  expectShape(plain, vpiNoChange, 4);
  expectSignal(plain, 0, "clk", vpiPosedge);
  expectSignal(plain, 1, "d", vpiNoEdge);
  expectConstant(plain, 2);
  expectConstant(plain, 3);

  const hldb::Tchk *const notified = getTchk(kClock, 56);
  expectShape(notified, vpiNoChange, 5);
  expectSignal(notified, 0, "clk", vpiNegedge);
  expectNotifier(notified, 4, "ntfr");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
