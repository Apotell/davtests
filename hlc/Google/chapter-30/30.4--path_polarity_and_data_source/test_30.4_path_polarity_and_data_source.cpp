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

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/mod_path.h>
#include <hldb/module.h>
#include <hldb/path_term.h>
#include <hldb/sv_vpi_user.h>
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
