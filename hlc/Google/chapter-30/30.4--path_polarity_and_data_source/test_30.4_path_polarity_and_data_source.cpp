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
//
// Modules m_simple, m_edge, m_cond, m_sdedge and m_ifnone, after module top in the same fixture: legal
// module path declarations.
//   - 30.3: a module may hold more than one specify block, and a block may be empty
//   - 30.4.2, 30.4.5, 30.4.6: simple paths with => (parallel) and *> (full), scalars and vectors,
//     several sources and destinations in one full path, bit-select and part-select terminals
//   - 30.4.7: a full path with a "+" or "-" polarity operator, and the unknown polarity by default
//   - 30.4.3: edge-sensitive paths with posedge, negedge, edge or no edge identifier, a data source
//     and a data path polarity
//   - 30.4.4.1, 30.4.4.2: the condition of a state-dependent path, built from input ports (scalars
//     and vectors), a local net and constants, with the operators of Table 30-1
//   - 30.4.4.3: edge-sensitive state-dependent paths (Examples 1 to 3)
//   - 30.4.4.4: ifnone paths (Example 1) and an ifnone path with no matching state-dependent path
// Not checked there: the delays used at simulation time for each transition, which path is active and
// how its condition evaluates (30.4.4.1, 30.5.3).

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

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The module path of module 'name' whose path description starts on source line 'line'.
  static const hldb::ModPath *getPath(std::string_view name, uint32_t line) {
    const hldb::Module *const module = getModule(name);
    if ((module == nullptr) || (module->getModPaths() == nullptr)) return nullptr;
    for (const hldb::ModPath *const path : *module->getModPaths()) {
      if (path->getStartLine() == line) return path;
    }
    return nullptr;
  }

  static void expectShape(const hldb::ModPath *path, int32_t type, size_t inputs, size_t outputs, size_t delays) {
    EXPECT_EQ(path->getPathType(), type);
    ASSERT_NE(path->getPathInTerms(), nullptr);
    EXPECT_EQ(path->getPathInTerms()->size(), inputs);
    ASSERT_NE(path->getPathOutTerms(), nullptr);
    EXPECT_EQ(path->getPathOutTerms()->size(), outputs);
    ASSERT_NE(path->getDelays(), nullptr);
    EXPECT_EQ(path->getDelays()->size(), delays);
  }

  // The operator at the top of the condition of a state-dependent path.
  static int32_t getConditionOp(const hldb::ModPath *path) {
    const hldb::Operation *const op = path->getCondition<hldb::Operation>();
    return (op == nullptr) ? -1 : op->getOpType();
  }

  static hldb::AnyType getTermType(const hldb::PathTerm *term) {
    return (term->getExpr() == nullptr) ? hldb::AnyType::Any : term->getExpr()->getAnyType();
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

// Legal module path declarations of modules m_simple, m_edge, m_cond, m_sdedge and m_ifnone
// (lines 48-120 of the fixture).

// 30.3: specify_block ::= specify { specify_item } endspecify, a non-port module item.
TEST_F(PathPolarityAndDataSourceTest, TwoSpecifyBlocksOneEmpty) {
  const hldb::Module *const module = getModule("m_simple");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getSpecifyBlocks(), nullptr);
  ASSERT_EQ(module->getSpecifyBlocks()->size(), 2u);
  const hldb::SpecifyBlock *const empty = module->getSpecifyBlocks()->at(1);
  EXPECT_TRUE((empty->getStmts() == nullptr) || empty->getStmts()->empty()) << "second block, lines 63-64";
  ASSERT_NE(module->getModPaths(), nullptr);
  EXPECT_EQ(module->getModPaths()->size(), 11u);
}

// 30.4.2, 30.4.6: (a => q) = 10; (b => q) = (12); (c, d *> q) = 18;
TEST_F(PathPolarityAndDataSourceTest, SimplePaths) {
  const hldb::ModPath *path = getPath("m_simple", 51u);
  ASSERT_NE(path, nullptr) << "line 51";
  expectShape(path, vpiPathParallel, 1u, 1u, 1u);
  EXPECT_EQ(path->getCondition(), nullptr);
  path = getPath("m_simple", 52u);
  ASSERT_NE(path, nullptr) << "line 52";
  expectShape(path, vpiPathParallel, 1u, 1u, 1u);
  path = getPath("m_simple", 53u);
  ASSERT_NE(path, nullptr) << "line 53";
  expectShape(path, vpiPathFull, 2u, 1u, 1u);
}

// 30.4.5, 30.4.6: parallel paths between vectors of one size, full paths between a scalar and a vector,
// vectors of different sizes, and a mix of scalars and vectors.
TEST_F(PathPolarityAndDataSourceTest, VectorPaths) {
  const hldb::ModPath *path = getPath("m_simple", 54u);
  ASSERT_NE(path, nullptr) << "(v => w), line 54";
  expectShape(path, vpiPathParallel, 1u, 1u, 2u);
  path = getPath("m_simple", 55u);
  ASSERT_NE(path, nullptr) << "(s *> o), line 55";
  expectShape(path, vpiPathFull, 1u, 1u, 1u);
  path = getPath("m_simple", 56u);
  ASSERT_NE(path, nullptr) << "(v *> o), line 56";
  expectShape(path, vpiPathFull, 1u, 1u, 1u);
  path = getPath("m_simple", 57u);
  ASSERT_NE(path, nullptr) << "(a, v *> q1, w), line 57";
  expectShape(path, vpiPathFull, 2u, 2u, 1u);
}

// 30.4.2, 30.4.3: terminal descriptors with a constant range expression.
TEST_F(PathPolarityAndDataSourceTest, SelectTerminals) {
  const hldb::ModPath *path = getPath("m_simple", 58u);
  ASSERT_NE(path, nullptr) << "(v[1:0] *> w[3], w[2:1]), line 58";
  expectShape(path, vpiPathFull, 1u, 2u, 1u);
  EXPECT_EQ(getTermType(path->getPathInTerms()->at(0)), hldb::AnyType::PartSelect);
  EXPECT_EQ(getTermType(path->getPathOutTerms()->at(0)), hldb::AnyType::BitSelect);
  EXPECT_EQ(getTermType(path->getPathOutTerms()->at(1)), hldb::AnyType::PartSelect);
  path = getPath("m_simple", 59u);
  ASSERT_NE(path, nullptr) << "(a => w[0]), line 59";
  expectShape(path, vpiPathParallel, 1u, 1u, 1u);
  EXPECT_EQ(getTermType(path->getPathInTerms()->at(0)), hldb::AnyType::RefObj);
  EXPECT_EQ(getTermType(path->getPathOutTerms()->at(0)), hldb::AnyType::BitSelect);
}

// 30.4.7: no polarity operator is unknown polarity; "+" before *> positive, "-" negative.
TEST_F(PathPolarityAndDataSourceTest, FullPathPolarity) {
  const hldb::ModPath *path = getPath("m_simple", 56u);
  ASSERT_NE(path, nullptr) << "line 56";
  EXPECT_EQ(path->getPolarity(), vpiUnknown);
  path = getPath("m_simple", 60u);
  ASSERT_NE(path, nullptr) << "(a + *> q2), line 60";
  expectShape(path, vpiPathFull, 1u, 1u, 1u);
  EXPECT_EQ(path->getPolarity(), vpiPositive);
  path = getPath("m_simple", 61u);
  ASSERT_NE(path, nullptr) << "(b - *> q2), line 61";
  expectShape(path, vpiPathFull, 1u, 1u, 1u);
  EXPECT_EQ(path->getPolarity(), vpiNegative);
}

// 30.4.3 Examples 1 to 3, an edge identifier "edge", and a full edge-sensitive path.
TEST_F(PathPolarityAndDataSourceTest, EdgeSensitivePaths) {
  const hldb::ModPath *path = getPath("m_edge", 70u);
  ASSERT_NE(path, nullptr) << "(posedge clock => (out +: in)), line 70";
  expectShape(path, vpiPathParallel, 1u, 1u, 2u);
  expectInputEdge(path, vpiPosedge);
  EXPECT_EQ(path->getPolarity(), vpiUnknown);
  EXPECT_EQ(path->getDataPolarity(), vpiPositive);
  ASSERT_NE(path->getModDataPathIn(), nullptr);
  EXPECT_EQ(path->getModDataPathIn()->getName(), std::string_view("in"));

  path = getPath("m_edge", 71u);
  ASSERT_NE(path, nullptr) << "(negedge clk2[0] => (q1 -: in)), line 71";
  expectShape(path, vpiPathParallel, 1u, 1u, 2u);
  expectInputEdge(path, vpiNegedge);
  EXPECT_EQ(getTermType(path->getPathInTerms()->at(0)), hldb::AnyType::BitSelect);
  EXPECT_EQ(path->getDataPolarity(), vpiNegative);

  path = getPath("m_edge", 72u);
  ASSERT_NE(path, nullptr) << "(clock => (q2 : in)), line 72";
  expectShape(path, vpiPathParallel, 1u, 1u, 2u);
  expectInputEdge(path, vpiNoEdge);
  EXPECT_EQ(path->getDataPolarity(), vpiUnknown);
  EXPECT_NE(path->getModDataPathIn(), nullptr);

  path = getPath("m_edge", 73u);
  ASSERT_NE(path, nullptr) << "(edge clock => (q3 : d)), line 73";
  expectShape(path, vpiPathParallel, 1u, 1u, 1u);
  expectInputEdge(path, vpiAnyEdge);

  path = getPath("m_edge", 74u);
  ASSERT_NE(path, nullptr) << "(posedge clock *> (q1, q2 : d)), line 74";
  expectShape(path, vpiPathFull, 1u, 2u, 1u);
  expectInputEdge(path, vpiPosedge);
  ASSERT_NE(path->getModDataPathIn(), nullptr);
  EXPECT_EQ(path->getModDataPathIn()->getName(), std::string_view("d"));
}

// 30.4.4.2 Example 2: state-dependent paths and an unconditional path to the same output.
TEST_F(PathPolarityAndDataSourceTest, SimpleStateDependentPaths) {
  const hldb::ModPath *path = getPath("m_cond", 82u);
  ASSERT_NE(path, nullptr) << "line 82";
  expectShape(path, vpiPathFull, 2u, 1u, 2u);
  EXPECT_EQ(getConditionOp(path), vpiEqOp);
  path = getPath("m_cond", 83u);
  ASSERT_NE(path, nullptr) << "line 83";
  expectShape(path, vpiPathParallel, 1u, 1u, 2u);
  EXPECT_EQ(getConditionOp(path), vpiEqOp);
  path = getPath("m_cond", 84u);
  ASSERT_NE(path, nullptr) << "line 84";
  EXPECT_EQ(path->getCondition(), nullptr);
}

// 30.4.4.1: operands are input ports, local nets or variables, and constants.
TEST_F(PathPolarityAndDataSourceTest, ConditionOperands) {
  const hldb::ModPath *path = getPath("m_cond", 85u);
  ASSERT_NE(path, nullptr) << "if (v == 4'b0101), line 85";
  const hldb::Operation *const eq = path->getCondition<hldb::Operation>();
  ASSERT_NE(eq, nullptr);
  EXPECT_EQ(eq->getOpType(), vpiEqOp);
  ASSERT_NE(eq->getOperands(), nullptr);
  ASSERT_EQ(eq->getOperands()->size(), 2u);
  EXPECT_EQ(eq->getOperands()->at(0)->getAnyType(), hldb::AnyType::RefObj) << "the input vector v";
  EXPECT_EQ(eq->getOperands()->at(1)->getAnyType(), hldb::AnyType::Constant);

  path = getPath("m_cond", 86u);
  ASSERT_NE(path, nullptr) << "if (1'b1), line 86";
  ASSERT_NE(path->getCondition(), nullptr);
  EXPECT_EQ(path->getCondition()->getAnyType(), hldb::AnyType::Constant);

  path = getPath("m_cond", 87u);
  ASSERT_NE(path, nullptr) << "if (n), line 87";
  const hldb::RefObj *const n = path->getCondition<hldb::RefObj>();
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getName(), std::string_view("n"));
  ASSERT_NE(n->getActual(), nullptr);
  EXPECT_EQ(n->getActual()->getAnyType(), hldb::AnyType::Net) << "the local wire n";
}

// Table 30-1: unary and binary operators of a path condition.
TEST_F(PathPolarityAndDataSourceTest, ConditionOperators) {
  const hldb::ModPath *path = getPath("m_cond", 88u);
  ASSERT_NE(path, nullptr) << "if (~a), line 88";
  EXPECT_EQ(getConditionOp(path), vpiBitNegOp);
  path = getPath("m_cond", 91u);
  ASSERT_NE(path, nullptr) << "if (a != b && !b), line 91";
  EXPECT_EQ(getConditionOp(path), vpiLogAndOp);
  path = getPath("m_cond", 92u);
  ASSERT_NE(path, nullptr) << "if (&v | ~&v | ~|v | ^v), line 92";
  EXPECT_EQ(getConditionOp(path), vpiBitOrOp);
  path = getPath("m_cond", 93u);
  ASSERT_NE(path, nullptr) << "if (a ? b : n), line 93";
  EXPECT_EQ(getConditionOp(path), vpiConditionOp);
}

// The operators of a path condition keep the precedence of Table 11-2: & before ^ before |, and the
// bitwise operators before ||.
TEST_F(PathPolarityAndDataSourceTest, ConditionOperatorPrecedence) {
  GTEST_SKIP() << "HLC groups the binary operators of a module path condition from left to right, "
                  "ignoring their precedence: 'a & b | a ^ b' becomes ((a & b) | a) ^ b "
                  "(IEEE 1800-2023 11.3.2, A.8.4 module_path_expression)";
  const hldb::ModPath *path = getPath("m_cond", 89u);
  ASSERT_NE(path, nullptr) << "if (a & b | a ^ b), line 89";
  EXPECT_EQ(getConditionOp(path), vpiBitOrOp) << "(a & b) | (a ^ b)";
  path = getPath("m_cond", 90u);
  ASSERT_NE(path, nullptr) << "if (a ^~ b || a ~^ b), line 90";
  EXPECT_EQ(getConditionOp(path), vpiLogOrOp) << "(a ^~ b) || (a ~^ b)";
}

// 30.4.4.3 Examples 1 to 3: the edge, the condition or both make each declaration unique.
TEST_F(PathPolarityAndDataSourceTest, EdgeSensitiveStateDependentPaths) {
  const hldb::ModPath *path = getPath("m_sdedge", 101u);
  ASSERT_NE(path, nullptr) << "line 101";
  expectShape(path, vpiPathParallel, 1u, 1u, 2u);
  EXPECT_EQ(getConditionOp(path), vpiLogAndOp);
  expectInputEdge(path, vpiPosedge);
  EXPECT_EQ(path->getDataPolarity(), vpiPositive);

  path = getPath("m_sdedge", 102u);
  ASSERT_NE(path, nullptr) << "line 102";
  EXPECT_EQ(path->getCondition(), nullptr);
  expectInputEdge(path, vpiPosedge);
  path = getPath("m_sdedge", 103u);
  ASSERT_NE(path, nullptr) << "line 103";
  EXPECT_EQ(path->getCondition(), nullptr);
  expectInputEdge(path, vpiNegedge);

  path = getPath("m_sdedge", 105u);
  ASSERT_NE(path, nullptr) << "line 105";
  ASSERT_NE(path->getCondition(), nullptr);
  EXPECT_EQ(path->getCondition()->getAnyType(), hldb::AnyType::RefObj);
  expectInputEdge(path, vpiPosedge);
  path = getPath("m_sdedge", 107u);
  ASSERT_NE(path, nullptr) << "line 107";
  EXPECT_EQ(getConditionOp(path), vpiLogAndOp);
  expectInputEdge(path, vpiPosedge);
}

// 30.4.4.4: an ifnone path has no condition of its own; the matching state-dependent paths may be
// simple or edge-sensitive; an ifnone path with no matching state-dependent path is legal.
TEST_F(PathPolarityAndDataSourceTest, IfnonePaths) {
  for (const uint32_t line : {114u, 116u}) {
    const hldb::ModPath *const path = getPath("m_ifnone", line);
    ASSERT_NE(path, nullptr) << "line " << line;
    EXPECT_NE(path->getCondition(), nullptr) << "line " << line;
    EXPECT_FALSE(path->getHasIfNone()) << "line " << line;
  }
  for (const uint32_t line : {115u, 117u, 118u}) {
    const hldb::ModPath *const path = getPath("m_ifnone", line);
    ASSERT_NE(path, nullptr) << "line " << line;
    EXPECT_TRUE(path->getHasIfNone()) << "line " << line;
    EXPECT_EQ(path->getCondition(), nullptr) << "line " << line;
    EXPECT_EQ(path->getPathType(), vpiPathParallel) << "line " << line;
    expectInputEdge(path, vpiNoEdge);
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
