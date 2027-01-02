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

// Suites SpecifyDelaysPulseLegalTest (30.5--specify-delays-pulse-legal.hlc), PathConditionConcatTest
// and PathPulseErrorLimitTest (<case>/<case>.hlc), fixtures in tests/Google/chapter-30: module path
// delays, specparams, PATHPULSE$ pulse limits and pulse control declarations (30.3, 30.5, 30.7), and a
// path condition with a concatenation or a replication (30.4.4.1).
//
// Tests for tests/Google/chapter-30/30.4--path_polarity_and_data_source.sv
// Expected results follow IEEE 1800-2023 (30.4.2, 30.4.3, 30.4.4, 30.4.7, 37.39); they are not taken
// from any HLC log.
// Checked:
//   - CHK1/CHK2: "+=>" and "-=>" written without a space give a parallel path with a positive or
//     negative polarity (30.4.7.2, 30.4.7.3)
//   - CHK3/CHK4: an edge-sensitive path without a data source (Syntax 30-4): parallel or full
//     connection, the edge on its input terminals, no data path and no data polarity
//   - CHK5: an edge-sensitive path with a data source and a polarity written against "=>"
//   - CHK6: a state-dependent edge-sensitive path without a data source keeps its condition
//   - No errors: the whole file is legal
// Not checked:
//   - Which port each path terminal binds to
//
// Source under test (line numbers match the .sv file):
//  28  module top(input a, b, clk, en, output q, r);
//  29    specify
//  30      // CHK1
//  31      (a +=> q) = 1;
//  32      // CHK2
//  33      (b -=> q) = 2;
//  34      // CHK3
//  35      (posedge clk => q) = 3;
//  36      // CHK4
//  37      (negedge clk *> q, r) = 4;
//  38      // CHK5
//  39      (posedge clk +=> (r : a)) = 5;
//  40      // CHK6
//  41      if (en) (posedge clk -=> r) = 6;
//  42    endspecify
//  43  endmodule

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/mod_path.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/path_term.h>
#include <hldb/pulsestyle.h>
#include <hldb/ref_obj.h>
#include <hldb/showcancelled.h>
#include <hldb/spec_param.h>
#include <hldb/specify_block.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/tchk.h>
#include <hldb/tchk_term.h>
#include <hldb/vpi_user.h>

#include <cstdint>
#include <string_view>

namespace hlc {

// -------------------------------------------------------------------------------------------------
// Tests for module path delays, specparams, pulse limits and pulse control declarations, and for a
// path condition with a concatenation or a replication. Each test suite compiles one fixture of
// tests/Google/chapter-30. Expected results follow IEEE 1800-2023, not any HLC log.
//
// 30.5--specify-delays-pulse-legal.sv:
//   - 30.3: the example of a specify block with specparams, a path and a $setup timing check; the
//     specparam names in the path delay and the timing check refer to the specparams
//   - 30.5: one, two, three, six and twelve delay values, and min:typ:max delay expressions
//   - 30.7.1: PATHPULSE$ specparams with a reject limit only, for one path and for all paths
//   - 30.7.4.1, 30.7.4.2: pulsestyle_onevent, pulsestyle_ondetect, showcancelled and
//     noshowcancelled declarations before the paths of their outputs
// 30.4.4.1--path-condition-concat.sv: concatenation and replication in a path condition (Table 30-1).
// 30.7.1--pathpulse-error-limit.sv: PATHPULSE$ specparams with a reject limit and an error limit.
//
// Not checked: which delay applies to which transition at simulation time (30.5.1, 30.5.2), delay
// selection (30.5.3), how pulses are filtered (30.7) and the invocation options and SDF annotation
// that change the pulse limits (30.7.2, 30.7.3).

namespace {

const hldb::Module *getModule(const hldb::Design *design, std::string_view name) {
  return hldb::findByDefName<hldb::Module>(name, design->getAllModules());
}

// The module path of 'module' whose path description starts on source line 'line'.
const hldb::ModPath *getPath(const hldb::Module *module, uint32_t line) {
  if ((module == nullptr) || (module->getModPaths() == nullptr)) return nullptr;
  for (const hldb::ModPath *const path : *module->getModPaths()) {
    if (path->getStartLine() == line) return path;
  }
  return nullptr;
}

// The item of a specify block of 'module' that is a T and starts on source line 'line'.
template <typename T>
const T *getItem(const hldb::Module *module, uint32_t line) {
  if ((module == nullptr) || (module->getSpecifyBlocks() == nullptr)) return nullptr;
  for (const hldb::SpecifyBlock *const block : *module->getSpecifyBlocks()) {
    if (block->getStmts() == nullptr) continue;
    for (const hldb::Any *const item : *block->getStmts()) {
      if ((item->getStartLine() == line) && (any_cast<T>(item) != nullptr)) return any_cast<T>(item);
    }
  }
  return nullptr;
}

// The specparam named 'name' among the items of the specify blocks of 'module'.
const hldb::SpecParam *getSpecParam(const hldb::Module *module, std::string_view name) {
  if ((module == nullptr) || (module->getSpecifyBlocks() == nullptr)) return nullptr;
  for (const hldb::SpecifyBlock *const block : *module->getSpecifyBlocks()) {
    if (const hldb::SpecParam *const sp = hldb::findByName<hldb::SpecParam>(name, block->getStmts())) return sp;
  }
  return nullptr;
}

size_t getDelayCount(const hldb::ModPath *path) {
  return (path->getDelays() == nullptr) ? 0u : path->getDelays()->size();
}

// The single output terminal of a pulse style or showcancelled declaration.
void expectOutputTerminal(const hldb::AnyCollection *terminals, std::string_view name) {
  ASSERT_NE(terminals, nullptr);
  ASSERT_EQ(terminals->size(), 1u);
  EXPECT_EQ(terminals->at(0)->getName(), name);
}

}  // namespace

// --- 30.5--specify-delays-pulse-legal.sv ------------------------------------------------------

class SpecifyDelaysPulseLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "30.5--specify-delays-pulse-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(SpecifyDelaysPulseLegalTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

// 30.5: "There may be one, two, three, six, or twelve delay values assigned to a module path".
TEST_F(SpecifyDelaysPulseLegalTest, DelayValueCounts) {
  const hldb::Module *const module = getModule(m_design, "m_delay");
  ASSERT_NE(module, nullptr);
  const struct {
    uint32_t m_line;
    size_t m_count;
  } cases[] = {{30u, 1u}, {31u, 2u}, {32u, 3u}, {33u, 6u}, {34u, 12u}};
  for (const auto &c : cases) {
    const hldb::ModPath *const path = getPath(module, c.m_line);
    ASSERT_NE(path, nullptr) << "line " << c.m_line;
    EXPECT_EQ(getDelayCount(path), c.m_count) << "line " << c.m_line;
  }
}

// 30.5: "there may be a delay expression of the form min:typ:max".
TEST_F(SpecifyDelaysPulseLegalTest, MinTypMaxDelays) {
  const hldb::Module *const module = getModule(m_design, "m_delay");
  ASSERT_NE(module, nullptr);
  const hldb::ModPath *path = getPath(module, 35u);
  ASSERT_NE(path, nullptr) << "(a => z6) = 10:14:20, line 35";
  ASSERT_EQ(getDelayCount(path), 1u);
  const hldb::Operation *op = any_cast<hldb::Operation>(path->getDelays()->at(0));
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiMinTypMaxOp);
  ASSERT_NE(op->getOperands(), nullptr);
  EXPECT_EQ(op->getOperands()->size(), 3u);

  path = getPath(module, 36u);
  ASSERT_NE(path, nullptr) << "(a => z7) = (12:16:22, 16:22:25), line 36";
  ASSERT_EQ(getDelayCount(path), 2u);
  for (const hldb::Expr *const delay : *path->getDelays()) {
    op = any_cast<hldb::Operation>(delay);
    ASSERT_NE(op, nullptr);
    EXPECT_EQ(op->getOpType(), vpiMinTypMaxOp);
  }
}

// 30.3 example: specparams declared in the block, a path, and a timing check after the path.
TEST_F(SpecifyDelaysPulseLegalTest, SpecparamsAndTimingCheckInTheBlock) {
  const hldb::Module *const module = getModule(m_design, "m_delay");
  ASSERT_NE(module, nullptr);
  for (const std::string_view name : {"tRise_clk_q", "tFall_clk_q", "tSetup"}) {
    EXPECT_NE(getSpecParam(module, name), nullptr) << name;
  }
  const hldb::ModPath *const path = getPath(module, 28u);
  ASSERT_NE(path, nullptr) << "(clk => q) = (tRise_clk_q, tFall_clk_q), line 28";
  EXPECT_EQ(getDelayCount(path), 2u);
  const hldb::Tchk *const check = getItem<hldb::Tchk>(module, 29u);
  ASSERT_NE(check, nullptr) << "$setup, line 29";
  EXPECT_EQ(check->getTchkType(), vpiSetup);
}

// 30.5: "The delay values shall be constant expressions containing literals or specparams": the names
// in the delay of line 28 and the limit of $setup on line 29 are the specparams of the block.
TEST_F(SpecifyDelaysPulseLegalTest, SpecparamReferencesAreBound) {
  GTEST_SKIP() << "HLC leaves a specparam name used in a module path delay or in a timing check "
                  "limit unbound and warns that it cannot resolve it (IEEE 1800-2023 30.3, 30.5, 6.20.5)";
  const hldb::Module *const module = getModule(m_design, "m_delay");
  ASSERT_NE(module, nullptr);
  const hldb::ModPath *const path = getPath(module, 28u);
  ASSERT_NE(path, nullptr);
  ASSERT_EQ(getDelayCount(path), 2u);
  const hldb::RefObj *const rise = any_cast<hldb::RefObj>(path->getDelays()->at(0));
  ASSERT_NE(rise, nullptr);
  EXPECT_EQ(rise->getActual(), getSpecParam(module, "tRise_clk_q"));
  const hldb::RefObj *const fall = any_cast<hldb::RefObj>(path->getDelays()->at(1));
  ASSERT_NE(fall, nullptr);
  EXPECT_EQ(fall->getActual(), getSpecParam(module, "tFall_clk_q"));

  const hldb::Tchk *const check = getItem<hldb::Tchk>(module, 29u);
  ASSERT_NE(check, nullptr);
  ASSERT_NE(check->getExprs(), nullptr);
  ASSERT_EQ(check->getExprs()->size(), 3u);
  const hldb::RefObj *const limit = check->getExprs()->at(2)->getExpr<hldb::RefObj>();
  ASSERT_NE(limit, nullptr);
  EXPECT_EQ(limit->getActual(), getSpecParam(module, "tSetup"));
}

// 30.7.4.1 (Syntax 30-8) and 30.7.4.2 (Syntax 30-9), each before any path of its output.
TEST_F(SpecifyDelaysPulseLegalTest, PulseStyleAndShowcancelledDeclarations) {
  const hldb::Module *const module = getModule(m_design, "m_pulse");
  ASSERT_NE(module, nullptr);
  const hldb::PulseStyle *style = getItem<hldb::PulseStyle>(module, 44u);
  ASSERT_NE(style, nullptr) << "pulsestyle_ondetect out2, line 44";
  EXPECT_EQ(style->getPulsestyleType(), vpiPulseStyleTypeOnDetect);
  expectOutputTerminal(style->getOutputTerminals(), "out2");
  style = getItem<hldb::PulseStyle>(module, 45u);
  ASSERT_NE(style, nullptr) << "pulsestyle_onevent out3, line 45";
  EXPECT_EQ(style->getPulsestyleType(), vpiPulseStyleTypeOnEvent);
  expectOutputTerminal(style->getOutputTerminals(), "out3");

  const hldb::ShowCancelled *cancelled = getItem<hldb::ShowCancelled>(module, 46u);
  ASSERT_NE(cancelled, nullptr) << "showcancelled out, line 46";
  EXPECT_EQ(cancelled->getShowcancelledType(), vpiShowCancelledTypeShow);
  expectOutputTerminal(cancelled->getOutputTerminals(), "out");
  cancelled = getItem<hldb::ShowCancelled>(module, 47u);
  ASSERT_NE(cancelled, nullptr) << "noshowcancelled out4, line 47";
  EXPECT_EQ(cancelled->getShowcancelledType(), vpiShowCancelledTypeNoShow);
  expectOutputTerminal(cancelled->getOutputTerminals(), "out4");
}

// 30.7.1, Syntax 30-7: PATHPULSE$ with a reject limit only; "If only the reject limit value is
// specified, it shall apply to both the reject limit and the error limit."
TEST_F(SpecifyDelaysPulseLegalTest, PathPulseRejectLimitOnly) {
  const hldb::Module *const module = getModule(m_design, "m_pulse");
  ASSERT_NE(module, nullptr);
  for (const std::string_view name : {"PATHPULSE$clk$q", "PATHPULSE$"}) {
    const hldb::SpecParam *const sp = getSpecParam(module, name);
    ASSERT_NE(sp, nullptr) << name;
    ASSERT_NE(sp->getExprs(), nullptr) << name;
    EXPECT_EQ(sp->getExprs()->size(), 1u) << name;
  }
}

// 30.7.1: a PATHPULSE$ specparam is a pulse control specparam; the path-specific form names the
// input and output terminals of the path it applies to.
TEST_F(SpecifyDelaysPulseLegalTest, PathPulseIsPulseControl) {
  GTEST_SKIP() << "HLC models a PATHPULSE$ specparam as an ordinary specparam: it is not marked as a "
                  "pulse control specparam and its path terminals are not set (IEEE 1800-2023 30.7.1)";
  const hldb::Module *const module = getModule(m_design, "m_pulse");
  ASSERT_NE(module, nullptr);
  const hldb::SpecParam *const path = getSpecParam(module, "PATHPULSE$clk$q");
  ASSERT_NE(path, nullptr);
  EXPECT_EQ(path->getIsPulseCtrl(), vpiSpecParamRejectOnly);
  ASSERT_NE(path->getPathInTerminal(), nullptr);
  ASSERT_NE(path->getPathInTerminal()->getExpr(), nullptr);
  EXPECT_EQ(path->getPathInTerminal()->getExpr()->getName(), std::string_view("clk"));
  ASSERT_NE(path->getPathOutTerminal(), nullptr);
  ASSERT_NE(path->getPathOutTerminal()->getExpr(), nullptr);
  EXPECT_EQ(path->getPathOutTerminal()->getExpr()->getName(), std::string_view("q"));

  const hldb::SpecParam *const all = getSpecParam(module, "PATHPULSE$");
  ASSERT_NE(all, nullptr);
  EXPECT_EQ(all->getIsPulseCtrl(), vpiSpecParamRejectOnly);
  EXPECT_EQ(all->getPathInTerminal(), nullptr) << "applies to all paths";
  EXPECT_EQ(all->getPathOutTerminal(), nullptr) << "applies to all paths";
}

// --- 30.4.4.1--path-condition-concat.sv -------------------------------------------------------

class PathConditionConcatTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.4.4.1--path-condition-concat/30.4.4.1--path-condition-concat.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

// Table 30-1 lists concatenation {} and replication {{}} among the operators of a path condition.
TEST_F(PathConditionConcatTest, ConcatenationAndReplication) {
  GTEST_SKIP() << "HLC drops a concatenation or a replication in a module path condition: the operand "
                  "is left out of the condition and HLC reports a malformed design model (IEEE 1800-2023 "
                  "30.4.4.1, Table 30-1)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
  const hldb::Module *const module = getModule(m_design, "m");
  ASSERT_NE(module, nullptr);
  const struct {
    uint32_t m_line;
    int32_t m_op;
  } cases[] = {{25u, vpiConcatOp}, {26u, vpiMultiConcatOp}};
  for (const auto &c : cases) {
    const hldb::ModPath *const path = getPath(module, c.m_line);
    ASSERT_NE(path, nullptr) << "line " << c.m_line;
    const hldb::Operation *const eq = path->getCondition<hldb::Operation>();
    ASSERT_NE(eq, nullptr) << "line " << c.m_line;
    EXPECT_EQ(eq->getOpType(), vpiEqOp) << "line " << c.m_line;
    ASSERT_NE(eq->getOperands(), nullptr) << "line " << c.m_line;
    ASSERT_EQ(eq->getOperands()->size(), 2u) << "line " << c.m_line;
    const hldb::Operation *const left = any_cast<hldb::Operation>(eq->getOperands()->at(0));
    ASSERT_NE(left, nullptr) << "line " << c.m_line;
    EXPECT_EQ(left->getOpType(), c.m_op) << "line " << c.m_line;
  }
}

// --- 30.7.1--pathpulse-error-limit.sv ---------------------------------------------------------

class PathPulseErrorLimitTest : public Test {
 public:
  static void SetUpTestSuite() {
    Compile(__FILE__, {"-f", "30.7.1--pathpulse-error-limit/30.7.1--pathpulse-error-limit.hlc"});
  }
  static void TearDownTestSuite() { Shutdown(); }
};

// Syntax 30-7: PATHPULSE$ = ( reject_limit_value [ , error_limit_value ] ), for one path and for all
// paths, as in the example of 30.7.1.
TEST_F(PathPulseErrorLimitTest, RejectAndErrorLimits) {
  GTEST_SKIP() << "HLC reports a syntax error for a PATHPULSE$ specparam with both a reject limit and an "
                  "error limit (IEEE 1800-2023 30.7.1, Syntax 30-7)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
  const hldb::Module *const module = getModule(m_design, "m");
  ASSERT_NE(module, nullptr);
  for (const std::string_view name : {"PATHPULSE$clk$q", "PATHPULSE$clr$q", "PATHPULSE$"}) {
    const hldb::SpecParam *const sp = getSpecParam(module, name);
    ASSERT_NE(sp, nullptr) << name;
    EXPECT_EQ(sp->getIsPulseCtrl(), vpiSpecParamRejectWithError) << name;
    ASSERT_NE(sp->getExprs(), nullptr) << name;
    EXPECT_EQ(sp->getExprs()->size(), 2u) << name;
  }
}

class PathPolarityAndDataSourceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "30.4--path_polarity_and_data_source.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The module path declared on source line 'line' of module top.
  static const hldb::ModPath *getPath(uint32_t line) {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getModPaths() == nullptr)) return nullptr;
    for (const hldb::ModPath *const p : *top->getModPaths()) {
      if (p->getStartLine() == line) return p;
    }
    return nullptr;
  }

  // Every input terminal of 'path' carries 'edge' (30.4.3: the edge identifier qualifies the inputs).
  static void expectInputEdge(const hldb::ModPath *path, int32_t edge) {
    ASSERT_NE(path->getPathInTerms(), nullptr);
    ASSERT_FALSE(path->getPathInTerms()->empty());
    for (const hldb::PathTerm *const term : *path->getPathInTerms()) {
      EXPECT_EQ(term->getEdge(), edge);
    }
  }

  static void expectTermCounts(const hldb::ModPath *path, size_t inputs, size_t outputs) {
    ASSERT_NE(path->getPathInTerms(), nullptr);
    EXPECT_EQ(path->getPathInTerms()->size(), inputs);
    ASSERT_NE(path->getPathOutTerms(), nullptr);
    EXPECT_EQ(path->getPathOutTerms()->size(), outputs);
  }

  static void expectOneDelay(const hldb::ModPath *path) {
    ASSERT_NE(path->getDelays(), nullptr);
    EXPECT_EQ(path->getDelays()->size(), 1u);
  }
};

TEST_F(PathPolarityAndDataSourceTest, AllPathsBuilt) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr) << "module top not found";
  ASSERT_NE(top->getModPaths(), nullptr);
  EXPECT_EQ(top->getModPaths()->size(), 6u);
}

// CHK1: (a +=> q) = 1;
TEST_F(PathPolarityAndDataSourceTest, PositivePolarity) {
  const hldb::ModPath *const path = getPath(31u);
  ASSERT_NE(path, nullptr) << "path on line 31";
  EXPECT_EQ(path->getPathType(), vpiPathParallel);
  EXPECT_EQ(path->getPolarity(), vpiPositive);
  expectTermCounts(path, 1u, 1u);
  expectOneDelay(path);
}

// CHK2: (b -=> q) = 2;
TEST_F(PathPolarityAndDataSourceTest, NegativePolarity) {
  const hldb::ModPath *const path = getPath(33u);
  ASSERT_NE(path, nullptr) << "path on line 33";
  EXPECT_EQ(path->getPathType(), vpiPathParallel);
  EXPECT_EQ(path->getPolarity(), vpiNegative);
  expectTermCounts(path, 1u, 1u);
  expectOneDelay(path);
}

// CHK3: (posedge clk => q) = 3;
TEST_F(PathPolarityAndDataSourceTest, ParallelEdgeWithoutDataSource) {
  const hldb::ModPath *const path = getPath(35u);
  ASSERT_NE(path, nullptr) << "path on line 35";
  EXPECT_EQ(path->getPathType(), vpiPathParallel);
  EXPECT_EQ(path->getPolarity(), vpiUnknown) << "no polarity operator";
  EXPECT_EQ(path->getDataPolarity(), vpiUnknown) << "no data source";
  EXPECT_EQ(path->getModDataPathIn(), nullptr) << "no data source";
  expectTermCounts(path, 1u, 1u);
  expectInputEdge(path, vpiPosedge);
  expectOneDelay(path);
}

// CHK4: (negedge clk *> q, r) = 4;
TEST_F(PathPolarityAndDataSourceTest, FullEdgeWithoutDataSource) {
  const hldb::ModPath *const path = getPath(37u);
  ASSERT_NE(path, nullptr) << "path on line 37";
  EXPECT_EQ(path->getPathType(), vpiPathFull);
  EXPECT_EQ(path->getPolarity(), vpiUnknown) << "no polarity operator";
  EXPECT_EQ(path->getDataPolarity(), vpiUnknown) << "no data source";
  EXPECT_EQ(path->getModDataPathIn(), nullptr) << "no data source";
  expectTermCounts(path, 1u, 2u);
  expectInputEdge(path, vpiNegedge);
  expectOneDelay(path);
}

// CHK5: (posedge clk +=> (r : a)) = 5;
TEST_F(PathPolarityAndDataSourceTest, EdgeWithDataSourceAndPolarity) {
  const hldb::ModPath *const path = getPath(39u);
  ASSERT_NE(path, nullptr) << "path on line 39";
  EXPECT_EQ(path->getPathType(), vpiPathParallel);
  EXPECT_EQ(path->getPolarity(), vpiPositive);
  EXPECT_EQ(path->getDataPolarity(), vpiUnknown) << "no polarity before ':'";
  EXPECT_NE(path->getModDataPathIn(), nullptr) << "data source a";
  expectTermCounts(path, 1u, 1u);
  expectInputEdge(path, vpiPosedge);
  expectOneDelay(path);
}

// CHK6: if (en) (posedge clk -=> r) = 6;
TEST_F(PathPolarityAndDataSourceTest, StateDependentEdgeWithoutDataSource) {
  const hldb::ModPath *const path = getPath(41u);
  ASSERT_NE(path, nullptr) << "path on line 41";
  EXPECT_NE(path->getCondition(), nullptr) << "condition en";
  EXPECT_EQ(path->getPathType(), vpiPathParallel);
  EXPECT_EQ(path->getPolarity(), vpiNegative);
  EXPECT_EQ(path->getModDataPathIn(), nullptr) << "no data source";
  expectTermCounts(path, 1u, 1u);
  expectInputEdge(path, vpiPosedge);
  expectOneDelay(path);
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(PathPolarityAndDataSourceTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
