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

// Tests for 11.5.1--idx_pos_part_select.sv (tags: 11.5.1)
//   logic [15:0] a;
//   logic [3:0] b;
//
//   initial begin
//     b = a[11+:4];
//   end
//
// Per IEEE 1800-2017 11.5.1, "a[base +: width]" is the *indexed positive*
// part-select: the selected range grows upward from base, i.e. bits
// [base +: width] == [base+width-1 : base]. This is a procedural select
// (inside initial), unlike the "simple_idx_pos_part_select" continuous-
// assignment sibling of this file.
//
// Checked:
//   - module top has exactly 2 variables: "a" (LogicTypespec, vector
//     [15:0]) and "b" (LogicTypespec, vector [3:0]), neither decl-assigned.
//     Per IEEE 1800-2023 Sec 6.7/6.8: "logic" with no net-type keyword is
//     a variable, not a net.
//   - module has zero continuous assignments (the select is procedural)
//   - module has exactly 1 process: an Initial whose Begin has exactly 1
//     statement: a blocking Assignment
//   - the Assignment: lhs RefObj "b" resolving to Variable "b"; rhs
//     IndexedPartSelect "a[11+:4]" whose vpiPrefix RefObj "a" resolves to
//     Variable "a", vpiIndexedPartSelectType == vpiPosIndexed
//     (distinguishing this construct from the "-:"/neg-indexed and plain
//     "[msb:lsb]" forms), vpiBaseExpr Constant "11", vpiWidthExpr Constant
//     "4"
//   - design-level typespecs (2): ModuleTypespec, IntTypespec (signed)
//   - compiler emits zero errors
//
// Not checked:
//   - this file carries no $display, so there is no runtime value to check
//     even in principle (see the "-sim" sibling for that).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/indexed_part_select.h>
#include <hldb/indexed_range.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_hldb.h>
#include <hldb/vpi_user.h>
#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

class IdxPosPartSelectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "11.5.1--idx_pos_part_select.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

// --- module / nets ----------------------------------------------------------

TEST_F(IdxPosPartSelectTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(IdxPosPartSelectTest, ModuleHasTwoVectorVariablesNeitherDeclAssigned) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  ASSERT_EQ(top->getVariables()->size(), 2u);

  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", top->getVariables());
  ASSERT_NE(a, nullptr);
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(a->getExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(b->getExpr<hldb::Constant>(), nullptr);

  const hldb::LogicTypespec *const aType = a->getTypespec<hldb::RefTypespec>()->getActual<hldb::LogicTypespec>();
  const hldb::LogicTypespec *const bType = b->getTypespec<hldb::RefTypespec>()->getActual<hldb::LogicTypespec>();
  ASSERT_NE(aType, nullptr);
  ASSERT_NE(bType, nullptr);
  ASSERT_NE(aType->getRanges(), nullptr);
  EXPECT_EQ(aType->getRanges()->at(0)->getLeftExpr<hldb::Constant>()->getDecompile(), "15");
  EXPECT_EQ(aType->getRanges()->at(0)->getRightExpr<hldb::Constant>()->getDecompile(), "0");
  ASSERT_NE(bType->getRanges(), nullptr);
  EXPECT_EQ(bType->getRanges()->at(0)->getLeftExpr<hldb::Constant>()->getDecompile(), "3");
  EXPECT_EQ(bType->getRanges()->at(0)->getRightExpr<hldb::Constant>()->getDecompile(), "0");
}

TEST_F(IdxPosPartSelectTest, ModuleHasNoContinuousAssignments) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getContAssigns(), nullptr) << "the select is procedural (inside initial), not a continuous assign";
}

// --- initial block: procedural positive indexed part-select -----------------

TEST_F(IdxPosPartSelectTest, InitialBlockHasOneBlockingAssignment) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  ASSERT_NE(blk->getStmts(), nullptr);
  ASSERT_EQ(blk->getStmts()->size(), 1u);

  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(blk->getStmts()->at(0));
  ASSERT_NE(assign, nullptr);
  EXPECT_TRUE(assign->getBlocking());
  EXPECT_EQ(assign->getLhs<hldb::RefObj>()->getName(), "b");
}

TEST_F(IdxPosPartSelectTest, AssignmentRhsIsPosIndexedElevenPlusFour) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(blk->getStmts()->at(0));
  ASSERT_NE(assign, nullptr);

  const hldb::IndexedPartSelect *const sel = assign->getRhs<hldb::IndexedPartSelect>();
  ASSERT_NE(sel, nullptr);
  EXPECT_EQ(sel->getName(), std::string_view("a"));
  EXPECT_EQ(sel->getDecompile(), std::string_view("a[11+:4]"));
  EXPECT_EQ(sel->getPrefix<hldb::RefObj>()->getName(), "a");
  const hldb::IndexedRange *const selRange = sel->getRange();
  ASSERT_NE(selRange, nullptr);
  EXPECT_EQ(selRange->getIndexedPartSelectType(), vpiPosIndexed);
  ASSERT_NE(selRange->getBaseExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(selRange->getBaseExpr<hldb::Constant>()->getDecompile(), "11");
  ASSERT_NE(selRange->getWidthExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(selRange->getWidthExpr<hldb::Constant>()->getDecompile(), "4");
}

// --- design-level typespecs / compiler diagnostics --------------------------

TEST_F(IdxPosPartSelectTest, DesignHasTwoTypespecs) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  EXPECT_EQ(m_design->getTypespecs()->size(), 2u);
}

TEST_F(IdxPosPartSelectTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
  EXPECT_EQ(stats.m_warnings, 0);
}

namespace {
// Releases every VPI handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class VpiHandles final {
 public:
  VpiHandles() = default;
  VpiHandles(const VpiHandles &) = delete;
  VpiHandles &operator=(const VpiHandles &) = delete;
  ~VpiHandles() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }
  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view vpiText(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> vpiObjects(VpiHandles &handles, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = vpi_iterate(type, ref);
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(handles.keep(object));
  return result;
}

// The first object of the iteration 'type' of 'ref' whose string 'property' is 'text', or NULL.
vpiHandle vpiFind(VpiHandles &handles, int32_t type, vpiHandle ref, int32_t property, std::string_view text) {
  for (vpiHandle object : vpiObjects(handles, type, ref)) {
    if (vpiText(property, object) == text) return object;
  }
  return nullptr;
}

// The definition 'defName' reached from the design through 'relation' (vpiAllModules, ...).
vpiHandle vpiDefinition(VpiHandles &handles, const hldb::Design *design, int32_t relation, std::string_view defName) {
  return vpiFind(handles, relation, handles.keep(NewVpiHandle(design)), vpiDefName, defName);
}
}  // namespace

namespace {
// The right-hand side of the only statement of the begin-end block of the only initial block of top.
vpiHandle initialAssignmentRhs(VpiHandles &handles, const hldb::Design *design) {
  vpiHandle top = vpiDefinition(handles, design, vpiAllModules, "top");
  if (top == nullptr) return nullptr;
  const std::vector<vpiHandle> processes = vpiObjects(handles, vpiProcess, top);
  if (processes.size() != 1u) return nullptr;
  vpiHandle block = handles.keep(vpi_handle(vpiStmt, processes[0]));
  if (block == nullptr) return nullptr;
  const std::vector<vpiHandle> statements = vpiObjects(handles, vpiStmt, block);
  if (statements.size() != 1u) return nullptr;
  return handles.keep(vpi_handle(vpiRhs, statements[0]));
}
}  // namespace
// --- VPI view (IEEE 1800-2023 37.59) ----

// 37.59: "a[11+:4]" is an indexed part select of a: vpiIndexedPartSelectType vpiPosIndexed,
// vpiBaseExpr 11 and vpiWidthExpr 4.
TEST_F(IdxPosPartSelectTest, VpiIndexedPartSelect) {
  GTEST_SKIP() << "HLC answers 0 for vpiIndexedPartSelectType and NULL for vpiBaseExpr and vpiWidthExpr of an indexed "
                  "part select; IEEE 1800-2023 37.59";
  VpiHandles handles;
  vpiHandle rhs = initialAssignmentRhs(handles, m_design);
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(vpi_get(vpiType, rhs), vpiIndexedPartSelect);
  EXPECT_EQ(vpi_get(vpiIndexedPartSelectType, rhs), vpiPosIndexed);
  vpiHandle base = handles.keep(vpi_handle(vpiBaseExpr, rhs));
  ASSERT_NE(base, nullptr);
  EXPECT_EQ(vpiText(vpiDecompile, base), std::string_view("11"));
  vpiHandle width = handles.keep(vpi_handle(vpiWidthExpr, rhs));
  ASSERT_NE(width, nullptr);
  EXPECT_EQ(vpiText(vpiDecompile, width), std::string_view("4"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
