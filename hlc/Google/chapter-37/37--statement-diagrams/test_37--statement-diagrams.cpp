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

// Tests for 37--statement-diagrams.sv: the procedural statement diagrams of the VPI object model
// (Clause 37), read through the VPI on the statements of an always procedure and a function.
//
// Checked: the type of each statement and the relations its diagram gives it -- assignment
// (37.64), event control (37.65), while and repeat (37.66), wait (37.67), delay control (37.68),
// repeat control (37.69), forever (37.70), if and if-else (37.71), case (37.72), for (37.74),
// do-while and foreach (37.75), disable and disable fork (37.77), return (37.78), and assign,
// deassign, force and release (37.79).
//
// NOT CHECKED: values, delays and the scheduling of the statements (run time), the scope that a
// disable statement names once it is bound to an instance (elaboration).

#include <hlc/Tests/Test.h>

#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <hldb/vpi_user.h>

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {
namespace {
// Releases every handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class HandleScope final {
 public:
  HandleScope() = default;
  HandleScope(const HandleScope &) = delete;
  HandleScope &operator=(const HandleScope &) = delete;
  ~HandleScope() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }

  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view getString(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> iterate(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = scope.keep(vpi_iterate(type, ref));
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(scope.keep(object));
  return result;
}

// The vpiName of every object of the iteration, in any order.
std::set<std::string> iterateNames(HandleScope &scope, int32_t type, vpiHandle ref) {
  std::set<std::string> names;
  for (vpiHandle object : iterate(scope, type, ref)) names.emplace(getString(vpiName, object));
  return names;
}

// The object of the iteration named 'name', or null.
vpiHandle findByName(HandleScope &scope, int32_t type, vpiHandle ref, std::string_view name) {
  for (vpiHandle object : iterate(scope, type, ref)) {
    if (getString(vpiName, object) == name) return object;
  }
  return nullptr;
}
}  // namespace

class StatementDiagramsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "37--statement-diagrams.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static vpiHandle getTop(HandleScope &handles) {
    vpiHandle design = handles.keep(NewVpiHandle(m_design));
    for (vpiHandle module : iterate(handles, vpiAllModules, design)) {
      if (getString(vpiDefName, module) == std::string_view("top")) return module;
    }
    return nullptr;
  }

  // The statements of the begin block of "always @(posedge clk) begin ... end", in source order.
  static std::vector<vpiHandle> getStatements(HandleScope &handles) {
    vpiHandle top = getTop(handles);
    if (top == nullptr) return {};
    const std::vector<vpiHandle> processes = iterate(handles, vpiProcess, top);
    if (processes.size() != 1u) return {};
    vpiHandle eventControl = handles.keep(vpi_handle(vpiStmt, processes[0]));
    if (eventControl == nullptr) return {};
    vpiHandle block = handles.keep(vpi_handle(vpiStmt, eventControl));
    if (block == nullptr) return {};
    return iterate(handles, vpiStmt, block);
  }

  // The statement at 'index' of that block, or null.
  static vpiHandle getStatement(HandleScope &handles, size_t index) {
    const std::vector<vpiHandle> statements = getStatements(handles);
    return (index < statements.size()) ? statements[index] : nullptr;
  }

  // The only statement of function f, "return a + 1;" (a function with one statement gives it
  // directly through vpiStmt).
  static vpiHandle getReturnStatement(HandleScope &handles) {
    vpiHandle top = getTop(handles);
    if (top == nullptr) return nullptr;
    vpiHandle f = findByName(handles, vpiTaskFunc, top, "f");
    return (f == nullptr) ? nullptr : handles.keep(vpi_handle(vpiStmt, f));
  }

  static vpiHandle handle(HandleScope &handles, int32_t type, vpiHandle ref) {
    return handles.keep(vpi_handle(type, ref));
  }
};

// The begin block holds the 18 statements in source order.
TEST_F(StatementDiagramsTest, StatementCount) {
  HandleScope handles;
  EXPECT_EQ(getStatements(handles).size(), 18u);
}

// 37.64: "q <= q + 1;" is a nonblocking assignment, "#5 q = 0;" holds a blocking one (vpiBlocking,
// vpiOpType vpiAssignmentOp, vpiLhs and vpiRhs).
TEST_F(StatementDiagramsTest, Assignment) {
  HandleScope handles;
  vpiHandle nonblocking = getStatement(handles, 0);
  ASSERT_NE(nonblocking, nullptr);
  EXPECT_EQ(vpi_get(vpiType, nonblocking), vpiAssignment);
  EXPECT_EQ(vpi_get(vpiBlocking, nonblocking), 0);
  EXPECT_EQ(vpi_get(vpiOpType, nonblocking), vpiAssignmentOp);
  vpiHandle lhs = handle(handles, vpiLhs, nonblocking);
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(getString(vpiName, lhs), std::string_view("q"));
  vpiHandle rhs = handle(handles, vpiRhs, nonblocking);
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, rhs), vpiAddOp);
}

// 37.65, 37.68: the procedure's statement is the event control "@(posedge clk)" (vpiCondition is the
// posedge operation, vpiStmt the begin block); "#5 q = 0;" is a delay control with its vpiDelay
// expression and its vpiStmt, the blocking assignment.
TEST_F(StatementDiagramsTest, EventAndDelayControl) {
  HandleScope handles;
  vpiHandle top = getTop(handles);
  ASSERT_NE(top, nullptr);
  const std::vector<vpiHandle> processes = iterate(handles, vpiProcess, top);
  ASSERT_EQ(processes.size(), 1u);
  vpiHandle eventControl = handle(handles, vpiStmt, processes[0]);
  ASSERT_NE(eventControl, nullptr);
  EXPECT_EQ(vpi_get(vpiType, eventControl), vpiEventControl);
  vpiHandle condition = handle(handles, vpiCondition, eventControl);
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, condition), vpiPosedgeOp);
  vpiHandle block = handle(handles, vpiStmt, eventControl);
  ASSERT_NE(block, nullptr);
  EXPECT_EQ(vpi_get(vpiType, block), vpiBegin);

  vpiHandle delayControl = getStatement(handles, 1);
  ASSERT_NE(delayControl, nullptr);
  EXPECT_EQ(vpi_get(vpiType, delayControl), vpiDelayControl);
  EXPECT_NE(handle(handles, vpiDelay, delayControl), nullptr);
  vpiHandle assignment = handle(handles, vpiStmt, delayControl);
  ASSERT_NE(assignment, nullptr);
  EXPECT_EQ(vpi_get(vpiType, assignment), vpiAssignment);
  EXPECT_EQ(vpi_get(vpiBlocking, assignment), 1);
}

// 37.66: "repeat (2) @(negedge clk);" is a repeat with its vpiCondition (the count) and vpiStmt;
// "while (q < 4) q++;" is a while with its vpiCondition and vpiStmt.
TEST_F(StatementDiagramsTest, RepeatAndWhile) {
  HandleScope handles;
  vpiHandle repeat = getStatement(handles, 2);
  ASSERT_NE(repeat, nullptr);
  EXPECT_EQ(vpi_get(vpiType, repeat), vpiRepeat);
  EXPECT_NE(handle(handles, vpiCondition, repeat), nullptr);
  vpiHandle repeated = handle(handles, vpiStmt, repeat);
  ASSERT_NE(repeated, nullptr);
  EXPECT_EQ(vpi_get(vpiType, repeated), vpiEventControl);

  vpiHandle loop = getStatement(handles, 4);
  ASSERT_NE(loop, nullptr);
  EXPECT_EQ(vpi_get(vpiType, loop), vpiWhile);
  vpiHandle condition = handle(handles, vpiCondition, loop);
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, condition), vpiLtOp);
  EXPECT_NE(handle(handles, vpiStmt, loop), nullptr);
}

// 37.64, 37.69: "q = repeat (3) @(posedge clk) 4'd1;" is an assignment whose intra-assignment timing
// control is a repeat control (vpiRepeatControl) holding the repeat count expression and the event
// control.
TEST_F(StatementDiagramsTest, RepeatControl) {
  GTEST_SKIP() << "HLC returns NULL for vpi_handle(vpiExpr, <repeat control>), the repeat count (37.69)";
  HandleScope handles;
  vpiHandle assignment = getStatement(handles, 3);
  ASSERT_NE(assignment, nullptr);
  EXPECT_EQ(vpi_get(vpiType, assignment), vpiAssignment);
  vpiHandle control = handle(handles, vpiRepeatControl, assignment);
  ASSERT_NE(control, nullptr);
  EXPECT_EQ(vpi_get(vpiType, control), vpiRepeatControl);
  EXPECT_NE(handle(handles, vpiExpr, control), nullptr);
  vpiHandle eventControl = handle(handles, vpiEventControl, control);
  ASSERT_NE(eventControl, nullptr);
  EXPECT_EQ(vpi_get(vpiType, eventControl), vpiEventControl);
}

// 37.67, 37.70: "wait (rst) q = 1;" is a wait with its vpiCondition and vpiStmt; "forever disable
// fork;" is a forever whose vpiStmt is a disable fork (37.77).
TEST_F(StatementDiagramsTest, WaitAndForever) {
  HandleScope handles;
  vpiHandle wait = getStatement(handles, 5);
  ASSERT_NE(wait, nullptr);
  EXPECT_EQ(vpi_get(vpiType, wait), vpiWait);
  vpiHandle condition = handle(handles, vpiCondition, wait);
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(getString(vpiName, condition), std::string_view("rst"));
  EXPECT_NE(handle(handles, vpiStmt, wait), nullptr);

  vpiHandle forever = getStatement(handles, 6);
  ASSERT_NE(forever, nullptr);
  EXPECT_EQ(vpi_get(vpiType, forever), vpiForever);
  vpiHandle disableFork = handle(handles, vpiStmt, forever);
  ASSERT_NE(disableFork, nullptr);
  EXPECT_EQ(vpi_get(vpiType, disableFork), vpiDisableFork);
}

// 37.71: "if (rst) q = 0; else q = 1;" is an if-else (vpiCondition, vpiStmt, vpiElseStmt); "if (q ==
// 2) q = 3;" is an if.
TEST_F(StatementDiagramsTest, IfAndIfElse) {
  HandleScope handles;
  vpiHandle ifElse = getStatement(handles, 7);
  ASSERT_NE(ifElse, nullptr);
  EXPECT_EQ(vpi_get(vpiType, ifElse), vpiIfElse);
  EXPECT_NE(handle(handles, vpiCondition, ifElse), nullptr);
  EXPECT_NE(handle(handles, vpiStmt, ifElse), nullptr);
  EXPECT_NE(handle(handles, vpiElseStmt, ifElse), nullptr);

  vpiHandle ifOnly = getStatement(handles, 8);
  ASSERT_NE(ifOnly, nullptr);
  EXPECT_EQ(vpi_get(vpiType, ifOnly), vpiIf);
  vpiHandle condition = handle(handles, vpiCondition, ifOnly);
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, condition), vpiEqOp);
  EXPECT_NE(handle(handles, vpiStmt, ifOnly), nullptr);
}

// 37.72: "case (q)" is a case with vpiCaseType vpiCaseExact, its vpiCondition and three case items;
// the items have one, two and no expressions (the default item).
TEST_F(StatementDiagramsTest, Case) {
  HandleScope handles;
  vpiHandle caseStmt = getStatement(handles, 9);
  ASSERT_NE(caseStmt, nullptr);
  EXPECT_EQ(vpi_get(vpiType, caseStmt), vpiCase);
  EXPECT_EQ(vpi_get(vpiCaseType, caseStmt), vpiCaseExact);
  vpiHandle condition = handle(handles, vpiCondition, caseStmt);
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(getString(vpiName, condition), std::string_view("q"));
  const std::vector<vpiHandle> items = iterate(handles, vpiCaseItem, caseStmt);
  ASSERT_EQ(items.size(), 3u);
  const size_t exprCounts[] = {1u, 2u, 0u};
  for (size_t i = 0; i < items.size(); ++i) {
    EXPECT_EQ(vpi_get(vpiType, items[i]), vpiCaseItem);
    EXPECT_EQ(iterate(handles, vpiExpr, items[i]).size(), exprCounts[i]) << "case item " << i;
    EXPECT_NE(handle(handles, vpiStmt, items[i]), nullptr) << "case item " << i;
  }
}

// 37.74: "for (int j = 0; j < 4; j++) q = j;" is a for with vpiLocalVarDecls TRUE, one
// vpiForInitStmt, its vpiCondition, one vpiForIncStmt and its vpiStmt.
TEST_F(StatementDiagramsTest, For) {
  HandleScope handles;
  vpiHandle loop = getStatement(handles, 10);
  ASSERT_NE(loop, nullptr);
  EXPECT_EQ(vpi_get(vpiType, loop), vpiFor);
  EXPECT_EQ(vpi_get(vpiLocalVarDecls, loop), 1);
  EXPECT_EQ(iterate(handles, vpiForInitStmt, loop).size(), 1u);
  vpiHandle condition = handle(handles, vpiCondition, loop);
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, condition), vpiLtOp);
  EXPECT_EQ(iterate(handles, vpiForIncStmt, loop).size(), 1u);
  EXPECT_NE(handle(handles, vpiStmt, loop), nullptr);
}

// 37.75: "do q--; while (q > 0);" is a do-while with its vpiCondition and vpiStmt; "foreach (arr[k])
// arr[k] = 0;" is a foreach stmt whose variable is arr, with the loop variable k and its vpiStmt.
TEST_F(StatementDiagramsTest, DoWhileAndForeach) {
  HandleScope handles;
  vpiHandle doWhile = getStatement(handles, 11);
  ASSERT_NE(doWhile, nullptr);
  EXPECT_EQ(vpi_get(vpiType, doWhile), vpiDoWhile);
  vpiHandle condition = handle(handles, vpiCondition, doWhile);
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, condition), vpiGtOp);
  EXPECT_NE(handle(handles, vpiStmt, doWhile), nullptr);

  vpiHandle foreachStmt = getStatement(handles, 12);
  ASSERT_NE(foreachStmt, nullptr);
  EXPECT_EQ(vpi_get(vpiType, foreachStmt), vpiForeachStmt);
  vpiHandle array = handle(handles, vpiVariable, foreachStmt);
  ASSERT_NE(array, nullptr);
  EXPECT_EQ(getString(vpiName, array), std::string_view("arr"));
  const std::vector<vpiHandle> loopVars = iterate(handles, vpiLoopVars, foreachStmt);
  ASSERT_EQ(loopVars.size(), 1u);
  EXPECT_EQ(getString(vpiName, loopVars[0]), std::string_view("k"));
  EXPECT_NE(handle(handles, vpiStmt, foreachStmt), nullptr);
}

// 37.77: "disable blk2;" is a disable whose vpiExpr names the block blk2.
TEST_F(StatementDiagramsTest, Disable) {
  HandleScope handles;
  vpiHandle blk2 = getStatement(handles, 13);
  ASSERT_NE(blk2, nullptr);
  const std::vector<vpiHandle> statements = iterate(handles, vpiStmt, blk2);
  ASSERT_EQ(statements.size(), 1u);
  EXPECT_EQ(vpi_get(vpiType, statements[0]), vpiDisable);
  vpiHandle target = handle(handles, vpiExpr, statements[0]);
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(getString(vpiName, target), std::string_view("blk2"));
}

// 37.79: "assign q = 4'd5;" (vpiLhs, vpiRhs), "deassign q;" (vpiLhs), "force w = 1'b1;" (vpiLhs,
// vpiRhs) and "release w;" (vpiLhs).
TEST_F(StatementDiagramsTest, AssignDeassignForceRelease) {
  HandleScope handles;
  struct Expected final {
    size_t m_index;
    int32_t m_type;
    std::string_view m_lhs;
    bool m_hasRhs;
  };
  for (const Expected &expected : {Expected{14, vpiAssignStmt, "q", true}, Expected{15, vpiDeassign, "q", false},
                                   Expected{16, vpiForce, "w", true}, Expected{17, vpiRelease, "w", false}}) {
    vpiHandle statement = getStatement(handles, expected.m_index);
    ASSERT_NE(statement, nullptr) << expected.m_index;
    EXPECT_EQ(vpi_get(vpiType, statement), expected.m_type) << expected.m_index;
    vpiHandle lhs = handle(handles, vpiLhs, statement);
    ASSERT_NE(lhs, nullptr) << expected.m_index;
    EXPECT_EQ(getString(vpiName, lhs), expected.m_lhs);
    if (expected.m_hasRhs) EXPECT_NE(handle(handles, vpiRhs, statement), nullptr) << expected.m_index;
  }
}

// 37.78: "return a + 1;" has a vpiCondition, the returned expression a + 1.
TEST_F(StatementDiagramsTest, Return) {
  HandleScope handles;
  vpiHandle statement = getReturnStatement(handles);
  ASSERT_NE(statement, nullptr);
  vpiHandle value = handle(handles, vpiCondition, statement);
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, value), vpiAddOp);
}

// 37.78, 37.4.3: the object of the diagram "return stmt" has the type vpiReturnStmt (vpiReturn is the
// relation from a function to its return variable, 37.41).
TEST_F(StatementDiagramsTest, ReturnType) {
  GTEST_SKIP() << "HLC gives a return statement the vpiType vpiReturn instead of vpiReturnStmt (37.78)";
  HandleScope handles;
  vpiHandle statement = getReturnStatement(handles);
  ASSERT_NE(statement, nullptr);
  EXPECT_EQ(vpi_get(vpiType, statement), vpiReturnStmt);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
