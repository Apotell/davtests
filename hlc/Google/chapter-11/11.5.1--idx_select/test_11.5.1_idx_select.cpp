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

// Tests for 11.5.1--idx_select.sv (tags: 11.5.1)
//   logic [15:0] a;
//   logic b;
//
//   initial begin
//     b = a[11];
//   end
//
// Per IEEE 1800-2017 11.5.1, "b = a[11]" is a *procedural* bit-select: unlike
// the "simple_idx_select" continuous-assignment sibling of this file, the
// select lives inside an initial block as a blocking Assignment, so the
// corners here are about the Initial/Begin process shape, not a ContAssign.
//
// Checked:
//   - module top has exactly 2 variables: "a" (LogicTypespec, vector
//     [15:0], no decl-assignment) and "b" (LogicTypespec, scalar -- no
//     packed dimension in the source, so no Range at all). Per IEEE
//     1800-2023 Sec 6.7/6.8: "logic" with no net-type keyword is a
//     variable, not a net.
//   - module has zero continuous assignments (the select is procedural)
//   - module has exactly 1 process: an Initial whose body is a Begin with
//     exactly 1 statement: a blocking Assignment
//   - the Assignment: lhs RefObj "b" resolving to Variable "b"; rhs
//     BitSelect "a[11]" whose vpiPrefix RefObj "a" resolves to Variable
//     "a" and whose vpiIndex is Constant "11" (decompile "11", value 11)
//   - both "a" and "b" have no getValue<Constant>() (neither is
//     decl-assigned; "b"'s value only ever comes from the statement below)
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
#include <hldb/bit_select.h>
#include <hldb/constant.h>
#include <hldb/design.h>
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

class IdxSelectTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "11.5.1--idx_select.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }
};

// --- module / nets ----------------------------------------------------------

TEST_F(IdxSelectTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(IdxSelectTest, ModuleHasVectorVariableAAndScalarVariableBNeitherDeclAssigned) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getVariables(), nullptr);
  ASSERT_EQ(top->getVariables()->size(), 2u);

  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", top->getVariables());
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", top->getVariables());
  ASSERT_NE(a, nullptr);
  ASSERT_NE(b, nullptr);

  const hldb::LogicTypespec *const aType = a->getTypespec<hldb::RefTypespec>()->getActual<hldb::LogicTypespec>();
  ASSERT_NE(aType, nullptr);
  ASSERT_NE(aType->getRanges(), nullptr);
  EXPECT_EQ(aType->getRanges()->at(0)->getLeftExpr<hldb::Constant>()->getDecompile(), "15");
  EXPECT_EQ(aType->getRanges()->at(0)->getRightExpr<hldb::Constant>()->getDecompile(), "0");

  const hldb::LogicTypespec *const bType = b->getTypespec<hldb::RefTypespec>()->getActual<hldb::LogicTypespec>();
  ASSERT_NE(bType, nullptr);
  EXPECT_EQ(bType->getRanges(), nullptr) << "'b' is declared as a bare scalar 'logic b;'";

  EXPECT_EQ(a->getExpr<hldb::Constant>(), nullptr) << "'a' has no decl-assignment";
  EXPECT_EQ(b->getExpr<hldb::Constant>(), nullptr) << "'b' is only ever assigned inside the initial block";
}

TEST_F(IdxSelectTest, ModuleHasNoContinuousAssignments) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(top->getContAssigns(), nullptr) << "the select is procedural (inside initial), not a continuous assign";
}

// --- initial block: procedural bit-select -----------------------------------

TEST_F(IdxSelectTest, InitialBlockHasOneBlockingAssignment) {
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
  EXPECT_NE(assign->getLhs<hldb::RefObj>()->getActual<hldb::Variable>(), nullptr);
}

TEST_F(IdxSelectTest, AssignmentRhsIsBitSelectAOfElevenIndexingVariableA) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(blk->getStmts()->at(0));
  ASSERT_NE(assign, nullptr);

  const hldb::BitSelect *const sel = assign->getRhs<hldb::BitSelect>();
  ASSERT_NE(sel, nullptr);
  EXPECT_EQ(sel->getName(), std::string_view("a"));
  EXPECT_EQ(sel->getDecompile(), std::string_view("a[11]"));
  EXPECT_EQ(sel->getPrefix<hldb::RefObj>()->getName(), "a");
  EXPECT_NE(sel->getPrefix<hldb::RefObj>()->getActual<hldb::Variable>(), nullptr);
  ASSERT_NE(sel->getIndex<hldb::Constant>(), nullptr);
  EXPECT_EQ(sel->getIndex<hldb::Constant>()->getDecompile(), "11");
}

// --- design-level typespecs / compiler diagnostics --------------------------

TEST_F(IdxSelectTest, DesignHasTwoTypespecs) {
  ASSERT_NE(m_design->getTypespecs(), nullptr);
  EXPECT_EQ(m_design->getTypespecs()->size(), 2u);
}

TEST_F(IdxSelectTest, CompilerReportsZeroErrors) {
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
// --- VPI view (IEEE 1800-2023 37.58) ----

// 37.58: "a[11]" is a bit select whose vpiIndex is the expression 11; 37.59 detail 2: its decompile
// is the source text a[11].
TEST_F(IdxSelectTest, VpiBitSelect) {
  VpiHandles handles;
  vpiHandle rhs = initialAssignmentRhs(handles, m_design);
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(vpi_get(vpiType, rhs), vpiBitSelect);
  EXPECT_EQ(vpiText(vpiDecompile, rhs), std::string_view("a[11]"));
  vpiHandle index = handles.keep(vpi_handle(vpiIndex, rhs));
  ASSERT_NE(index, nullptr);
  EXPECT_EQ(vpiText(vpiDecompile, index), std::string_view("11"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
