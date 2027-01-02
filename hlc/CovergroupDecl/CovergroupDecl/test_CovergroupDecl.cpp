/*
 Copyright 2026 Alain Dargelas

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

// Validates the IEEE 1800-2017 Sec 19 covergroup HLDB model HLC builds.
// Tests covergroup declarations nested inside a module body so they are
// reachable via module->getCoverGroups().
//
// The tests marked IEEE 1800-2023 also cover where a covergroup can be defined (19.3), covergroups in
// classes (19.4), coverpoints and their bins (19.5) and crosses (19.6).
//
// DUT (dut.sv) declares inside module covergroup_dut:
//   cg_basic   -- 3 coverpoints, 2 crosses, interleaved coverage_options
//   cg_clocked -- covergroup with @(posedge clk) sampling event
//
// CoverGroup stores all coverage_spec_or_option items (coverpoint,
// cover_cross, coverage_option) in order via getStmts() AnyCollection.
// There are no separate typed getCoverPoints()/getCoverCross() accessors.
//
// CoverPoint stores cover_bin and coverage_option items in source order via
// getStmts() (bins_body_group, mirrors the covergroup_declaration stmt pattern).
// All bins and options are accessible at parse time.
//
// CoverCross::getCrossItems() holds one RefObj per cross item, bound to the
// coverpoint it names, or to a variable crossed directly (IEEE 1800-2023 19.6).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/bit_select.h>
#include <hldb/bit_typespec.h>
#include <hldb/checker_decl.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/cover_bin.h>
#include <hldb/cover_cross.h>
#include <hldb/cover_group.h>
#include <hldb/cover_group_typespec.h>
#include <hldb/cover_point.h>
#include <hldb/coverage_option.h>
#include <hldb/design.h>
#include <hldb/event_control.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/interface.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/part_select.h>
#include <hldb/program.h>
#include <hldb/range.h>
#include <hldb/real_typespec.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/scope.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/tf_call.h>
#include <hldb/typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class CovergroupDeclTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CovergroupDecl.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::CoverGroup *findCG(const hldb::CoverGroupCollection *col, std::string_view name) {
    if (col == nullptr) return nullptr;
    for (const hldb::CoverGroup *cg : *col) {
      if (cg->getName() == name) return cg;
    }
    return nullptr;
  }

  // Find a CoverPoint by name inside the covergroup's ordered stmt list.
  static const hldb::CoverPoint *findCP(hldb::AnyCollection *stmts, std::string_view name) {
    if (stmts == nullptr) return nullptr;
    for (hldb::Any *item : *stmts) {
      if (const auto *cp = any_cast<hldb::CoverPoint>(item)) {
        if (cp->getName() == name) return cp;
      }
    }
    return nullptr;
  }

  // Find a CoverCross by name inside the covergroup's ordered stmt list.
  static const hldb::CoverCross *findCX(hldb::AnyCollection *stmts, std::string_view name) {
    if (stmts == nullptr) return nullptr;
    for (hldb::Any *item : *stmts) {
      if (const auto *cx = any_cast<hldb::CoverCross>(item)) {
        if (cx->getName() == name) return cx;
      }
    }
    return nullptr;
  }

  // Return the first CoverBin from a CoverPoint's stmt collection, or nullptr.
  static const hldb::CoverBin *firstBin(const hldb::CoverPoint *cp) {
    if (cp == nullptr) return nullptr;
    const auto *stmts = cp->getStmts();
    if (stmts == nullptr) return nullptr;
    for (hldb::Any *item : *stmts) {
      if (const auto *bin = any_cast<hldb::CoverBin>(item)) return bin;
    }
    return nullptr;
  }

  // Return the Nth CoverBin (0-based) from the stmt collection, or nullptr.
  static const hldb::CoverBin *getBinAt(const hldb::CoverPoint *cp, size_t idx) {
    if (cp == nullptr) return nullptr;
    const auto *stmts = cp->getStmts();
    if (stmts == nullptr) return nullptr;
    size_t count = 0;
    for (hldb::Any *item : *stmts) {
      if (const auto *bin = any_cast<hldb::CoverBin>(item)) {
        if (count++ == idx) return bin;
      }
    }
    return nullptr;
  }

  // Count CoverBin items in a CoverPoint's stmt collection.
  static size_t countBins(const hldb::CoverPoint *cp) {
    if (cp == nullptr) return 0;
    const auto *stmts = cp->getStmts();
    if (stmts == nullptr) return 0;
    size_t count = 0;
    for (hldb::Any *item : *stmts) {
      if (any_cast<hldb::CoverBin>(item)) ++count;
    }
    return count;
  }

  // Return the first CoverageOption from a CoverPoint's stmt collection, or nullptr.
  static const hldb::CoverageOption *firstOption(const hldb::CoverPoint *cp) {
    if (cp == nullptr) return nullptr;
    const auto *stmts = cp->getStmts();
    if (stmts == nullptr) return nullptr;
    for (hldb::Any *item : *stmts) {
      if (const auto *opt = any_cast<hldb::CoverageOption>(item)) return opt;
    }
    return nullptr;
  }

  // Count items of type T in the covergroup's ordered stmt list.
  template <typename T>
  static size_t countType(hldb::AnyCollection *stmts) {
    if (stmts == nullptr) return 0;
    size_t count = 0;
    for (hldb::Any *item : *stmts) {
      if (any_cast<T>(item)) ++count;
    }
    return count;
  }
};

// --- Module and covergroup presence ----

TEST_F(CovergroupDeclTest, ModuleExists) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr) << "Module covergroup_dut not found";
}

TEST_F(CovergroupDeclTest, TwoCoverGroups) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cgs = mod->getCoverGroups();
  ASSERT_NE(cgs, nullptr) << "Module has no covergroup declarations";
  EXPECT_EQ(cgs->size(), 2u) << "Expected cg_basic and cg_clocked in covergroup_dut";
}

TEST_F(CovergroupDeclTest, CgBasicFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr) << "cg_basic not found in module";
}

TEST_F(CovergroupDeclTest, CgClockedFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_clocked");
  ASSERT_NE(cg, nullptr) << "cg_clocked not found in module";
}

// --- cg_basic structure: ordered stmt list ----
// getStmts() is the AnyCollection holding coverage_option, cover_point, and
// cover_cross items in source order.

TEST_F(CovergroupDeclTest, CgBasicHasStmts) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  EXPECT_NE(cg->getStmts(), nullptr) << "cg_basic should have stmt items";
}

TEST_F(CovergroupDeclTest, CgBasicThreeCoverPoints) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  EXPECT_EQ(countType<hldb::CoverPoint>(cg->getStmts()), 3u) << "Expected cp_op, cp_addr, and cp_valid";
}

TEST_F(CovergroupDeclTest, CgBasicTwoCoverCrosses) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  EXPECT_EQ(countType<hldb::CoverCross>(cg->getStmts()), 2u) << "Expected cx_op_addr and cx_three_way";
}

// Coverage options are interleaved in stmts; verify total item count.
TEST_F(CovergroupDeclTest, CgBasicStmtTotalCount) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *stmts = cg->getStmts();
  ASSERT_NE(stmts, nullptr);
  // [0] coverage_option, [1] cp_op, [2] coverage_option, [3] cp_addr,
  // [4] cp_valid, [5] cx_op_addr, [6] cx_three_way = 7 items
  EXPECT_EQ(stmts->size(), 7u) << "cg_basic should have 7 ordered stmt items";
}

// --- cross_item_list: 2-way cross ----

TEST_F(CovergroupDeclTest, TwoWayCrossFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_op_addr");
  ASSERT_NE(cx, nullptr) << "2-way cross cx_op_addr not found";
}

// --- cross_item_list: 3-way cross ----
// cross_item_list grammar: cross_item COMMA cross_item (COMMA cross_item)*
// A 3-way cross exercises the repeating (COMMA cross_item)* portion.
// Each cross_item is a plain identifier naming a coverpoint of the covergroup.

TEST_F(CovergroupDeclTest, ThreeWayCrossFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_three_way");
  ASSERT_NE(cx, nullptr) << "3-way cross cx_three_way not found";
}

TEST_F(CovergroupDeclTest, ThreeWayCrossName) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_three_way");
  ASSERT_NE(cx, nullptr);
  EXPECT_EQ(cx->getName(), "cx_three_way");
}

TEST_F(CovergroupDeclTest, CrossItemsTypedCollectionNullAtParseTime) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_three_way");
  ASSERT_NE(cx, nullptr);
  EXPECT_NE(cx->getCrossItems(), nullptr) << "getCrossItems() should hold RefObj collection";
}

// cross_item_list: RefObj placeholders stored in getStmts() at parse time.
// Two items: cp_op and cp_addr.
TEST_F(CovergroupDeclTest, TwoWayCrossHasTwoStmts) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_op_addr");
  ASSERT_NE(cx, nullptr);
  ASSERT_NE(cx->getCrossItems(), nullptr) << "cx_op_addr stmts should hold cross item RefObjs";
  EXPECT_EQ(cx->getCrossItems()->size(), 2u) << "2-way cross should have 2 RefObj items in stmts";
}

// Three items: cp_op, cp_addr, cp_valid -- exercises the repeating grammar rule.
TEST_F(CovergroupDeclTest, ThreeWayCrossHasThreeStmts) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_three_way");
  ASSERT_NE(cx, nullptr);
  ASSERT_NE(cx->getCrossItems(), nullptr) << "cx_three_way cross-items should hold cross item RefObjs";
  EXPECT_EQ(cx->getCrossItems()->size(), 3u) << "3-way cross should have 3 RefObj items in cross-items";
}

// Validate the cross item names are correct and in source order.
TEST_F(CovergroupDeclTest, ThreeWayCrossStmtNames) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_three_way");
  ASSERT_NE(cx, nullptr);
  const auto *items = cx->getCrossItems();
  ASSERT_NE(items, nullptr);
  ASSERT_EQ(items->size(), 3u);
  EXPECT_EQ((*items)[0]->getName(), std::string_view("cp_op")) << "first cross item should be cp_op";
  EXPECT_EQ((*items)[1]->getName(), std::string_view("cp_addr")) << "second cross item should be cp_addr";
  EXPECT_EQ((*items)[2]->getName(), std::string_view("cp_valid")) << "third cross item should be cp_valid";
  // IEEE 1800-2023 19.6: each cross item names a coverpoint of the covergroup.
  for (const hldb::RefObj *const item : *items) {
    EXPECT_EQ(item->getActual(), findCP(cg->getStmts(), item->getName())) << item->getName();
  }
}

// --- cp_op coverpoint ----
// CoverPoint stores the first declared bin via getCoverBin() (card:1).
// cp_op's first bin is "rd" (regular bins, binType=0, isWildcard=false).

TEST_F(CovergroupDeclTest, CpOpFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_op");
  ASSERT_NE(cp, nullptr) << "cp_op not found";
}

TEST_F(CovergroupDeclTest, CpOpHasFirstBin) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_op");
  ASSERT_NE(cp, nullptr);
  EXPECT_NE(firstBin(cp), nullptr) << "cp_op should have at least one bin";
}

TEST_F(CovergroupDeclTest, CpOpFirstBinIsRegular) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_op");
  ASSERT_NE(cp, nullptr);
  const auto *bin = firstBin(cp);
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getBinType(), vpiBinsTypeBins) << "First bin 'rd' should be regular";
  EXPECT_FALSE(bin->getIsWildcard());
}

// --- cp_addr coverpoint ----
// cp_addr's first bin is "lo" (regular bins covering low nibble).

TEST_F(CovergroupDeclTest, CpAddrFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_addr");
  ASSERT_NE(cp, nullptr) << "cp_addr not found";
}

TEST_F(CovergroupDeclTest, CpAddrHasFirstBin) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_addr");
  ASSERT_NE(cp, nullptr);
  EXPECT_NE(firstBin(cp), nullptr) << "cp_addr should have at least one bin";
}

TEST_F(CovergroupDeclTest, CpAddrFirstBinIsRegular) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_addr");
  ASSERT_NE(cp, nullptr);
  const auto *bin = firstBin(cp);
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getBinType(), vpiBinsTypeBins) << "First bin 'lo' should be regular";
}

// --- cp_valid coverpoint ----

TEST_F(CovergroupDeclTest, CpValidFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_valid");
  ASSERT_NE(cp, nullptr) << "cp_valid not found";
}

TEST_F(CovergroupDeclTest, CpValidHasFirstBin) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_basic");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_valid");
  ASSERT_NE(cp, nullptr);
  EXPECT_NE(firstBin(cp), nullptr) << "cp_valid should have at least one bin";
}

// --- cg_clocked ----

TEST_F(CovergroupDeclTest, CgClockedHasSamplingEvent) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_clocked");
  ASSERT_NE(cg, nullptr);
  EXPECT_NE(cg->getCoverageEvent(), nullptr) << "cg_clocked should have a sampling event (@posedge clk)";
}

TEST_F(CovergroupDeclTest, CgClockedOneCoverPoint) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_clocked");
  ASSERT_NE(cg, nullptr);
  EXPECT_EQ(countType<hldb::CoverPoint>(cg->getStmts()), 1u) << "Expected only cp_state";
}

TEST_F(CovergroupDeclTest, CgClockedCpStateName) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("covergroup_dut", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_clocked");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_state");
  ASSERT_NE(cp, nullptr) << "cp_state not found in cg_clocked";
}

// --- module top ----
// module top declares covergroup cg @(posedge clk) with coverpoints a, b
// and a cross c whose body has 3 bins_selection items (select_expressions).
// Cross stmts: 2 RefObj cross items (a, b) + 3 CoverBin from body = 5 total.

TEST_F(CovergroupDeclTest, ModuleTopExists) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr) << "Module top not found";
}

TEST_F(CovergroupDeclTest, ModuleTopCgFound) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr) << "cg not found in module top";
}

TEST_F(CovergroupDeclTest, ModuleTopCgTwoCoverPoints) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  EXPECT_EQ(countType<hldb::CoverPoint>(cg->getStmts()), 2u) << "Expected coverpoints a and b";
}

TEST_F(CovergroupDeclTest, ModuleTopCgHasSamplingEvent) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  EXPECT_NE(cg->getCoverageEvent(), nullptr) << "cg in top should have @(posedge clk) event";
}

TEST_F(CovergroupDeclTest, ModuleTopCrossCBodyFiveStmts) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "c");
  ASSERT_NE(cx, nullptr) << "cross c not found in cg";
  ASSERT_NE(cx->getStmts(), nullptr);
  // 3 CoverBin from bins_selection body (c1, c2, c3)
  EXPECT_EQ(cx->getStmts()->size(), 3u) << "Expected 2 cross-item RefObjs + 3 body CoverBins";
}

// Helper: find a CoverBin by name inside a cross's stmt collection.
static const hldb::CoverBin *findCrossBin(const hldb::CoverCross *cx, std::string_view name) {
  if (cx == nullptr || cx->getStmts() == nullptr) return nullptr;
  for (hldb::Any *item : *cx->getStmts()) {
    if (const auto *bin = any_cast<hldb::CoverBin>(item)) {
      if (bin->getName() == name) return bin;
    }
  }
  return nullptr;
}

// cross c:
//   bins c1 = ! binsof(a) intersect {[100:200]}
//     -> value: NOT( INTERSECT(RefObj("a"), ListOp([100:200])) )
//   bins c2 = binsof(a.a2) || binsof(b.b2)
//     -> value: LOGOR(INTERSECT(RefObj("a.a2")), INTERSECT(RefObj("b.b2")))
//   bins c3 = binsof(a.a1) && binsof(b.b4)
//     -> value: LOGAND(INTERSECT(RefObj("a.a1")), INTERSECT(RefObj("b.b4")))
// A binsof without an intersect (IEEE 1800-2023 19.6.1) is an intersect operation of the bins only.
static const hldb::RefObj *getBinsof(const hldb::Any *condition) {
  const hldb::Operation *const op = any_cast<hldb::Operation>(condition);
  if ((op == nullptr) || (op->getOpType() != vpiIntersectOp)) return nullptr;
  if ((op->getOperands() == nullptr) || (op->getOperands()->size() != 1u)) return nullptr;
  return any_cast<hldb::RefObj>(op->getOperands()->at(0));
}

TEST_F(CovergroupDeclTest, ModuleTopCrossBinC1HasValue) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cx = findCX(findCG(mod->getCoverGroups(), "cg")->getStmts(), "c");
  ASSERT_NE(cx, nullptr);
  const auto *bin = findCrossBin(cx, "c1");
  ASSERT_NE(bin, nullptr) << "bins c1 not found";
  ASSERT_NE(bin->getValue(), nullptr) << "c1 should have a value (NOT INTERSECT expr)";
  // c1 = ! binsof(a) intersect {[100:200]} -> NOT operation
  SCOPED_TRACE("c1 value AnyType=" + std::to_string((int)bin->getValue()->getAnyType()));
  const auto *notOp = any_cast<hldb::Operation>(bin->getValue());
  ASSERT_NE(notOp, nullptr) << "c1 value should be an Operation (NOT)";
  EXPECT_EQ(notOp->getOpType(), vpiNotOp) << "c1 outer op should be vpiNotOp";
}

TEST_F(CovergroupDeclTest, ModuleTopCrossBinC2HasValue) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cx = findCX(findCG(mod->getCoverGroups(), "cg")->getStmts(), "c");
  ASSERT_NE(cx, nullptr);
  const auto *bin = findCrossBin(cx, "c2");
  ASSERT_NE(bin, nullptr) << "bins c2 not found";
  ASSERT_NE(bin->getValue(), nullptr) << "c2 should have a value (binsof || binsof)";
  // c2 = binsof(a.a2) || binsof(b.b2) -> logical-OR operation
  const auto *orOp = any_cast<hldb::Operation>(bin->getValue());
  ASSERT_NE(orOp, nullptr) << "c2 value should be an Operation (||)";
  EXPECT_EQ(orOp->getOpType(), vpiLogOrOp) << "c2 op should be vpiLogOrOp";
  ASSERT_NE(orOp->getOperands(), nullptr);
  ASSERT_EQ(orOp->getOperands()->size(), 2u) << "|| should have two operands";
  // left operand: binsof(a.a2)
  const hldb::RefObj *const lhs = getBinsof(orOp->getOperands()->at(0));
  ASSERT_NE(lhs, nullptr) << "left operand of || should be a binsof";
  EXPECT_EQ(lhs->getName(), std::string_view("a2"));
  EXPECT_EQ(lhs->getDecompile(), std::string_view("a.a2"));
  // right operand: binsof(b.b2)
  const hldb::RefObj *const rhs = getBinsof(orOp->getOperands()->at(1));
  ASSERT_NE(rhs, nullptr) << "right operand of || should be a binsof";
  EXPECT_EQ(rhs->getName(), std::string_view("b2"));
  EXPECT_EQ(rhs->getDecompile(), std::string_view("b.b2"));
}

TEST_F(CovergroupDeclTest, ModuleTopCrossBinC3HasValue) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cx = findCX(findCG(mod->getCoverGroups(), "cg")->getStmts(), "c");
  ASSERT_NE(cx, nullptr);
  const auto *bin = findCrossBin(cx, "c3");
  ASSERT_NE(bin, nullptr) << "bins c3 not found";
  ASSERT_NE(bin->getValue(), nullptr) << "c3 should have a value (binsof && binsof)";
  // c3 = binsof(a.a1) && binsof(b.b4) -> logical-AND operation
  const auto *andOp = any_cast<hldb::Operation>(bin->getValue());
  ASSERT_NE(andOp, nullptr) << "c3 value should be an Operation (&&)";
  EXPECT_EQ(andOp->getOpType(), vpiLogAndOp) << "c3 op should be vpiLogAndOp";
  ASSERT_NE(andOp->getOperands(), nullptr);
  ASSERT_EQ(andOp->getOperands()->size(), 2u) << "&& should have two operands";
  // left operand: binsof(a.a1)
  const hldb::RefObj *const lhs = getBinsof(andOp->getOperands()->at(0));
  ASSERT_NE(lhs, nullptr) << "left operand of && should be a binsof";
  EXPECT_EQ(lhs->getName(), std::string_view("a1"));
  EXPECT_EQ(lhs->getDecompile(), std::string_view("a.a1"));
  // right operand: binsof(b.b4)
  const hldb::RefObj *const rhs = getBinsof(andOp->getOperands()->at(1));
  ASSERT_NE(rhs, nullptr) << "right operand of && should be a binsof";
  EXPECT_EQ(rhs->getName(), std::string_view("b4"));
  EXPECT_EQ(rhs->getDecompile(), std::string_view("b.b4"));
}

TEST_F(CovergroupDeclTest, ModuleTopCoverPointAHasFourBins) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "a");
  ASSERT_NE(cp, nullptr) << "coverpoint 'a' not found";
  EXPECT_EQ(countBins(cp), 4u) << "Expected bins a1, a2, a3, a4";
}

TEST_F(CovergroupDeclTest, ModuleTopCoverPointBHasFourBins) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "b");
  ASSERT_NE(cp, nullptr) << "coverpoint 'b' not found";
  EXPECT_EQ(countBins(cp), 4u) << "Expected bins b1, b2, b3, b4";
}

TEST_F(CovergroupDeclTest, ModuleTopCoverPointABinNames) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "a");
  ASSERT_NE(cp, nullptr);
  ASSERT_EQ(countBins(cp), 4u);
  EXPECT_EQ(getBinAt(cp, 0)->getName(), "a1");
  EXPECT_EQ(getBinAt(cp, 1)->getName(), "a2");
  EXPECT_EQ(getBinAt(cp, 2)->getName(), "a3");
  EXPECT_EQ(getBinAt(cp, 3)->getName(), "a4");
}

TEST_F(CovergroupDeclTest, ModuleTopBinA1HasValue) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "a");
  ASSERT_NE(cp, nullptr);
  const auto *b = getBinAt(cp, 0);
  ASSERT_NE(b, nullptr);
  // bin a1 = { [0:63] } -- value is a vpiListOp Operation wrapping a Range
  EXPECT_NE(b->getValue(), nullptr) << "bins a1 should have a value (vpiListOp from range_list)";
}

TEST_F(CovergroupDeclTest, ModuleTopBinA2HasValue) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "a");
  ASSERT_NE(cp, nullptr);
  const auto *b = getBinAt(cp, 1);
  ASSERT_NE(b, nullptr);
  EXPECT_NE(b->getValue(), nullptr) << "bins a2 should have a value (vpiListOp from range_list)";
}

// coverpoint a stmts order: a1(bin), option.weight(opt), a2(bin), a3(bin),
//                           option.at_least(opt), a4(bin) -- 6 items total.
TEST_F(CovergroupDeclTest, ModuleTopCoverPointAStmtCount) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "a");
  ASSERT_NE(cp, nullptr);
  ASSERT_NE(cp->getStmts(), nullptr);
  EXPECT_EQ(cp->getStmts()->size(), 6u) << "Expected 4 bins + 2 interleaved options";
}

TEST_F(CovergroupDeclTest, ModuleTopCoverPointAStmtOrderPreserved) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "a");
  ASSERT_NE(cp, nullptr);
  const auto *stmts = cp->getStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 6u);
  // [0] a1 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[0]), nullptr) << "[0] expected CoverBin (a1)";
  // [1] option.weight = 2 (CoverageOption)
  EXPECT_NE(any_cast<hldb::CoverageOption>((*stmts)[1]), nullptr) << "[1] expected CoverageOption";
  // [2] a2 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[2]), nullptr) << "[2] expected CoverBin (a2)";
  // [3] a3 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[3]), nullptr) << "[3] expected CoverBin (a3)";
  // [4] option.at_least = 1 (CoverageOption)
  EXPECT_NE(any_cast<hldb::CoverageOption>((*stmts)[4]), nullptr) << "[4] expected CoverageOption";
  // [5] a4 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[5]), nullptr) << "[5] expected CoverBin (a4)";
}

// coverpoint b stmts order: option.weight(opt), b1(bin), b2(bin),
//                           option.auto_bin_max(opt), b3(bin), b4(bin) -- 6 items.
TEST_F(CovergroupDeclTest, ModuleTopCoverPointBStmtCount) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "b");
  ASSERT_NE(cp, nullptr);
  ASSERT_NE(cp->getStmts(), nullptr);
  EXPECT_EQ(cp->getStmts()->size(), 6u) << "Expected 4 bins + 2 interleaved options";
}

TEST_F(CovergroupDeclTest, ModuleTopCoverPointBStmtOrderPreserved) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "b");
  ASSERT_NE(cp, nullptr);
  const auto *stmts = cp->getStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 6u);
  // [0] option.weight = 1 (CoverageOption -- before first bin)
  EXPECT_NE(any_cast<hldb::CoverageOption>((*stmts)[0]), nullptr) << "[0] expected CoverageOption";
  // [1] b1 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[1]), nullptr) << "[1] expected CoverBin (b1)";
  // [2] b2 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[2]), nullptr) << "[2] expected CoverBin (b2)";
  // [3] option.auto_bin_max = 8 (CoverageOption -- in middle)
  EXPECT_NE(any_cast<hldb::CoverageOption>((*stmts)[3]), nullptr) << "[3] expected CoverageOption";
  // [4] b3 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[4]), nullptr) << "[4] expected CoverBin (b3)";
  // [5] b4 (CoverBin)
  EXPECT_NE(any_cast<hldb::CoverBin>((*stmts)[5]), nullptr) << "[5] expected CoverBin (b4)";
}

// --- module cg_extra ----
// Helper: find a CoverCross with an empty name (unlabeled cross).
static const hldb::CoverCross *findUnlabeledCX(hldb::AnyCollection *stmts) {
  if (stmts == nullptr) return nullptr;
  for (hldb::Any *item : *stmts) {
    if (const auto *cx = any_cast<hldb::CoverCross>(item)) {
      if (cx->getName().empty()) return cx;
    }
  }
  return nullptr;
}
// Helper: find a CoverPoint with an empty name (unlabeled coverpoint).
static const hldb::CoverPoint *findUnlabeledCP(hldb::AnyCollection *stmts) {
  if (stmts == nullptr) return nullptr;
  for (hldb::Any *item : *stmts) {
    if (const auto *cp = any_cast<hldb::CoverPoint>(item)) {
      if (cp->getName().empty()) return cp;
    }
  }
  return nullptr;
}

TEST_F(CovergroupDeclTest, CgExtraModuleExists) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr) << "Module cg_extra not found";
}

TEST_F(CovergroupDeclTest, CgExtraFiveCovergroups) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cgs = mod->getCoverGroups();
  ASSERT_NE(cgs, nullptr);
  EXPECT_EQ(cgs->size(), 5u) << "Expected cg_params, cg_typed, cg_iff, cg_bins, cg_sampled";
}

// cg_params: tf_port_item_list + @(posedge clk) clocking event
TEST_F(CovergroupDeclTest, CgParamsHasSamplingEvent) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_params");
  ASSERT_NE(cg, nullptr) << "cg_params not found";
  EXPECT_NE(cg->getCoverageEvent(), nullptr) << "cg_params should have @(posedge clk) sampling event";
}

// cg_typed: data_type_or_implicit id COLON COVERPOINT (typed coverpoint)
TEST_F(CovergroupDeclTest, CpTypedHasTypespec) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_typed");
  ASSERT_NE(cg, nullptr) << "cg_typed not found";
  const auto *cp = findCP(cg->getStmts(), "cp_typed");
  ASSERT_NE(cp, nullptr) << "cp_typed not found";
  EXPECT_NE(cp->getTypespec(), nullptr) << "Typed coverpoint cp_typed should have a RefTypespec";
}

// cg_iff: IFF on coverpoint, IFF on cross, unlabeled coverpoint, unlabeled cross
TEST_F(CovergroupDeclTest, CpGuardedHasIffCondition) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_iff");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_guarded");
  ASSERT_NE(cp, nullptr) << "cp_guarded not found";
  EXPECT_NE(cp->getCondition(), nullptr) << "cp_guarded should have IFF condition";
}

TEST_F(CovergroupDeclTest, CxIffHasCondition) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_iff");
  ASSERT_NE(cg, nullptr);
  const auto *cx = findCX(cg->getStmts(), "cx_iff");
  ASSERT_NE(cx, nullptr) << "cx_iff not found";
  EXPECT_NE(cx->getCondition(), nullptr) << "cx_iff should have IFF guard";
}

TEST_F(CovergroupDeclTest, CgIffHasTwoCrosses) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_iff");
  ASSERT_NE(cg, nullptr);
  EXPECT_EQ(countType<hldb::CoverCross>(cg->getStmts()), 2u) << "Expected cx_iff (labeled) and one unlabeled cross";
}

TEST_F(CovergroupDeclTest, CgIffHasUnlabeledCross) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_iff");
  ASSERT_NE(cg, nullptr);
  EXPECT_NE(findUnlabeledCX(cg->getStmts()), nullptr) << "Expected an unlabeled cover_cross in cg_iff";
}

TEST_F(CovergroupDeclTest, CgIffHasUnlabeledCoverPoint) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_iff");
  ASSERT_NE(cg, nullptr);
  EXPECT_NE(findUnlabeledCP(cg->getStmts()), nullptr) << "Expected an unlabeled coverpoint in cg_iff";
}

// cg_bins: advanced bin forms (transition, array, default, default sequence,
//          WITH filter, per-bin IFF, coverage_option in body)
TEST_F(CovergroupDeclTest, CpTransHasFirstBin) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_bins");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_trans");
  ASSERT_NE(cp, nullptr) << "cp_trans not found";
  EXPECT_NE(firstBin(cp), nullptr) << "cp_trans should have a transition bin (rd_to_wr)";
}

TEST_F(CovergroupDeclTest, CpArrHasFirstBin) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_bins");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_arr");
  ASSERT_NE(cp, nullptr) << "cp_arr not found";
  EXPECT_NE(firstBin(cp), nullptr) << "cp_arr should have an array bin (quarters[4])";
}

// IEEE 1800-2023 19.5: "To create a fixed number of bins for a set of values, a single
// positive integral expression is specified inside the square brackets."
// 'bins quarters[4] = {[4'h0:4'hF]};' -- size 4, value the range list.
TEST_F(CovergroupDeclTest, CpArrBinHasArraySizeAndRangeListValue) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_bins");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_arr");
  ASSERT_NE(cp, nullptr);
  const hldb::CoverBin *const bin = firstBin(cp);
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getName(), std::string_view("quarters"));
  const hldb::Constant *const size = bin->getArraySize<hldb::Constant>();
  ASSERT_NE(size, nullptr);
  EXPECT_EQ(size->getDecompile(), std::string_view("4"));
  const hldb::Operation *const value = bin->getValue<hldb::Operation>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getOpType(), vpiListOp);
  EXPECT_EQ(bin->getWith(), nullptr);
  EXPECT_EQ(bin->getCondition(), nullptr);
}

// IEEE 1800-2023 19.5.1.1: "The with clause specifies that only those values in the
// covergroup_range_list that satisfy the given expression ... are included in the bin."
// 'bins hi_half = {[4'h0:4'hF]} with (item > 7);'
TEST_F(CovergroupDeclTest, CpWithBinHasWithClause) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_bins");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_with");
  ASSERT_NE(cp, nullptr);
  const hldb::CoverBin *const bin = firstBin(cp);
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getName(), std::string_view("hi_half"));
  ASSERT_NE(bin->getValue<hldb::Operation>(), nullptr);
  EXPECT_EQ(bin->getValue<hldb::Operation>()->getOpType(), vpiListOp);
  const hldb::Operation *const with = bin->getWith<hldb::Operation>();
  ASSERT_NE(with, nullptr);
  EXPECT_EQ(with->getOpType(), vpiGtOp);
  EXPECT_EQ(bin->getArraySize(), nullptr);
  EXPECT_EQ(bin->getCondition(), nullptr);
}

// IEEE 1800-2023 19.5: "An iff construct at the end of a bin definition provides a per-bin
// guard condition." 'bins rd = {2'b00} iff (en);'
TEST_F(CovergroupDeclTest, CpBinIffBinHasGuardCondition) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_bins");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_bin_iff");
  ASSERT_NE(cp, nullptr);
  const hldb::CoverBin *const bin = firstBin(cp);
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getName(), std::string_view("rd"));
  ASSERT_NE(bin->getValue(), nullptr);
  const hldb::RefObj *const guard = bin->getCondition<hldb::RefObj>();
  ASSERT_NE(guard, nullptr);
  EXPECT_EQ(guard->getName(), std::string_view("en"));
  EXPECT_EQ(bin->getArraySize(), nullptr);
  EXPECT_EQ(bin->getWith(), nullptr);
}

TEST_F(CovergroupDeclTest, CpDefHasFirstBin) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_bins");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_def");
  ASSERT_NE(cp, nullptr) << "cp_def not found";
  EXPECT_NE(firstBin(cp), nullptr) << "cp_def should have a default bin";
}

TEST_F(CovergroupDeclTest, CpOptBodyHasCoverageOption) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_bins");
  ASSERT_NE(cg, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_opt_body");
  ASSERT_NE(cp, nullptr) << "cp_opt_body not found";
  EXPECT_NE(firstOption(cp), nullptr) << "cp_opt_body should have coverage_option (option.auto_bin_max)";
}

// cg_sampled: WITH FUNCTION SAMPLE coverage_event
TEST_F(CovergroupDeclTest, CgSampledHasSamplingEvent) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_sampled");
  ASSERT_NE(cg, nullptr) << "cg_sampled not found";
  EXPECT_NE(cg->getCoverageEvent(), nullptr) << "cg_sampled should have 'with function sample(...)' event";
}

// IEEE 1800-2023 19.8.1: 'with function sample(input logic [3:0] v_a, input logic [1:0] v_o)'
// declares the covergroup's sample() method with those arguments, so the coverage event is
// a function 'sample' owning both argument declarations.
TEST_F(CovergroupDeclTest, CgSampledEventIsSampleFunctionWithArguments) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_sampled");
  ASSERT_NE(cg, nullptr) << "cg_sampled not found";
  const hldb::Function *const sample = cg->getCoverageEvent<hldb::Function>();
  ASSERT_NE(sample, nullptr) << "coverage event should be the sample() function";
  EXPECT_EQ(sample->getName(), std::string_view("sample"));
  ASSERT_NE(sample->getIODecls(), nullptr);
  ASSERT_EQ(sample->getIODecls()->size(), 2u);
  EXPECT_EQ(sample->getIODecls()->at(0)->getName(), std::string_view("v_a"));
  EXPECT_EQ(sample->getIODecls()->at(0)->getDirection(), vpiInput);
  EXPECT_EQ(sample->getIODecls()->at(1)->getName(), std::string_view("v_o"));
  EXPECT_EQ(sample->getIODecls()->at(1)->getDirection(), vpiInput);
}

// IEEE 1800-2023 19.8.1: the formals of 'with function sample' are visible in the covergroup, "in
// coverpoint and cross expressions, guards, and bins". Each use of v_a / v_o in cg_sampled refers to
// the argument declaration of sample().
static const hldb::CoverGroup *getSampled(const hldb::Design *design) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", design->getAllModules());
  if ((mod == nullptr) || (mod->getCoverGroups() == nullptr)) return nullptr;
  for (const hldb::CoverGroup *const cg : *mod->getCoverGroups()) {
    if (cg->getName() == "cg_sampled") return cg;
  }
  return nullptr;
}

static const hldb::IODecl *getSampleFormal(const hldb::Design *design, std::string_view name) {
  const hldb::CoverGroup *const cg = getSampled(design);
  const hldb::Function *const sample = (cg == nullptr) ? nullptr : cg->getCoverageEvent<hldb::Function>();
  return (sample == nullptr) ? nullptr : hldb::findByName<hldb::IODecl>(name, sample->getIODecls());
}

// 'cp_sa : coverpoint v_a'
TEST_F(CovergroupDeclTest, SampledCoverpointExpressionRefersToFormal) {
  ASSERT_NE(getSampled(m_design), nullptr);
  const hldb::CoverPoint *const cp = findCP(getSampled(m_design)->getStmts(), "cp_sa");
  ASSERT_NE(cp, nullptr);
  const hldb::RefObj *const expr = cp->getExpr<hldb::RefObj>();
  ASSERT_NE(expr, nullptr);
  ASSERT_NE(getSampleFormal(m_design, "v_a"), nullptr);
  EXPECT_EQ(expr->getActual(), getSampleFormal(m_design, "v_a"));
}

// 'cp_so : coverpoint v_o iff (v_a);'
TEST_F(CovergroupDeclTest, SampledCoverpointGuardRefersToFormal) {
  ASSERT_NE(getSampled(m_design), nullptr);
  const hldb::CoverPoint *const cp = findCP(getSampled(m_design)->getStmts(), "cp_so");
  ASSERT_NE(cp, nullptr);
  const hldb::RefObj *const expr = cp->getExpr<hldb::RefObj>();
  ASSERT_NE(expr, nullptr);
  ASSERT_NE(getSampleFormal(m_design, "v_o"), nullptr);
  EXPECT_EQ(expr->getActual(), getSampleFormal(m_design, "v_o"));
  const hldb::RefObj *const guard = cp->getCondition<hldb::RefObj>();
  ASSERT_NE(guard, nullptr);
  EXPECT_EQ(guard->getName(), std::string_view("v_a"));
  ASSERT_NE(getSampleFormal(m_design, "v_a"), nullptr);
  EXPECT_EQ(guard->getActual(), getSampleFormal(m_design, "v_a"));
}

// 'bins hi = {[4'h8:4'hF]} iff (v_o);'
TEST_F(CovergroupDeclTest, SampledBinGuardRefersToFormal) {
  ASSERT_NE(getSampled(m_design), nullptr);
  const hldb::CoverPoint *const cp = findCP(getSampled(m_design)->getStmts(), "cp_sa");
  ASSERT_NE(cp, nullptr);
  const hldb::CoverBin *const bin = getBinAt(cp, 1);
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getName(), std::string_view("hi"));
  const hldb::RefObj *const guard = bin->getCondition<hldb::RefObj>();
  ASSERT_NE(guard, nullptr);
  ASSERT_NE(getSampleFormal(m_design, "v_o"), nullptr);
  EXPECT_EQ(guard->getActual(), getSampleFormal(m_design, "v_o"));
}

// 'cx_s : cross cp_sa, v_o iff (v_o);' -- cross item v_o (19.6: a variable crossed directly) and
// the cross guard.
TEST_F(CovergroupDeclTest, SampledCrossItemAndGuardReferToFormal) {
  ASSERT_NE(getSampled(m_design), nullptr);
  const hldb::CoverCross *const cx = findCX(getSampled(m_design)->getStmts(), "cx_s");
  ASSERT_NE(cx, nullptr);
  ASSERT_NE(getSampleFormal(m_design, "v_o"), nullptr);
  const hldb::RefObj *const item = hldb::findByName<hldb::RefObj>("v_o", cx->getCrossItems());
  ASSERT_NE(item, nullptr);
  EXPECT_EQ(item->getActual(), getSampleFormal(m_design, "v_o"));
  const hldb::RefObj *const cpItem = hldb::findByName<hldb::RefObj>("cp_sa", cx->getCrossItems());
  ASSERT_NE(cpItem, nullptr);
  EXPECT_EQ(cpItem->getActual(), findCP(getSampled(m_design)->getStmts(), "cp_sa"));
  const hldb::RefObj *const guard = cx->getCondition<hldb::RefObj>();
  ASSERT_NE(guard, nullptr);
  EXPECT_EQ(guard->getActual(), getSampleFormal(m_design, "v_o"));
}

// IEEE 1800-2023 19.3: the formal arguments of a covergroup (passed to new()) are visible in its
// body. 'bins above_lo = {[4'h0:4'hF]} with (item > lo);' in cg_params(input int lo = 0, ...).
TEST_F(CovergroupDeclTest, CgParamsBinRefersToCovergroupFormal) {
  const hldb::Module *mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const auto *cg = findCG(mod->getCoverGroups(), "cg_params");
  ASSERT_NE(cg, nullptr);
  const hldb::IODecl *const lo = hldb::findByName<hldb::IODecl>("lo", cg->getIODecls());
  ASSERT_NE(lo, nullptr);
  const auto *cp = findCP(cg->getStmts(), "cp_pp");
  ASSERT_NE(cp, nullptr);
  const hldb::CoverBin *const bin = getBinAt(cp, 1);
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getName(), std::string_view("above_lo"));
  const hldb::Operation *const with = bin->getWith<hldb::Operation>();
  ASSERT_NE(with, nullptr);
  EXPECT_EQ(with->getOpType(), vpiGtOp);
  ASSERT_NE(with->getOperands(), nullptr);
  ASSERT_EQ(with->getOperands()->size(), 2u);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(with->getOperands()->at(1));
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), std::string_view("lo"));
  EXPECT_EQ(ref->getActual(), lo);
}

// --- IEEE 1800-2023 19.3: where a covergroup can be defined ----
// "A covergroup can be defined in a package, module, program, interface, checker, or class."

static const hldb::CoverGroup *findCoverGroup(const hldb::Scope *scope, std::string_view name) {
  return (scope == nullptr) ? nullptr : hldb::findByName<hldb::CoverGroup>(name, scope->getCoverGroups());
}

static const hldb::Variable *findVariable(const hldb::Scope *scope, std::string_view name) {
  return (scope == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, scope->getVariables());
}

// The covergroup that the type of the instance variable 'name' denotes.
static const hldb::CoverGroup *getInstanceCoverGroup(const hldb::Scope *scope, std::string_view name) {
  const hldb::Variable *const inst = findVariable(scope, name);
  if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return nullptr;
  const hldb::CoverGroupTypespec *const typespec = inst->getTypespec()->getActual<hldb::CoverGroupTypespec>();
  return (typespec == nullptr) ? nullptr : typespec->getCoverGroup();
}

// The 'new' call that initializes the instance 'name'.
static const hldb::FuncCall *getConstructorCall(const hldb::Scope *scope, std::string_view name) {
  const hldb::Variable *const inst = findVariable(scope, name);
  const hldb::FuncCall *const call = (inst == nullptr) ? nullptr : inst->getExpr<hldb::FuncCall>();
  return ((call != nullptr) && (call->getName() == "new")) ? call : nullptr;
}

// The declaration that the expression, a plain name, refers to.
static const hldb::Any *getReferenced(const hldb::Any *expr) {
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
  return (ref == nullptr) ? nullptr : ref->getActual();
}

// The actual arguments of the 'new' call of the instance 'name'.
static std::vector<const hldb::Any *> getConstructorActuals(const hldb::Scope *scope, std::string_view name) {
  std::vector<const hldb::Any *> actuals;
  const hldb::FuncCall *const call = getConstructorCall(scope, name);
  if ((call == nullptr) || (call->getArguments() == nullptr)) return actuals;
  for (const hldb::Any *const any : *call->getArguments()) {
    const hldb::NamedArgument *const argument = any_cast<hldb::NamedArgument>(any);
    actuals.emplace_back((argument == nullptr) ? any : argument->getHighConn());
  }
  return actuals;
}

// '<cp> : coverpoint <signal>;' in a covergroup declared in 'scope'; 'expected' is the declaration
// of the signal.
static void expectCovergroupInScope(const hldb::Scope *scope, std::string_view cg, std::string_view cp,
                                    const hldb::Any *expected) {
  const hldb::CoverGroup *const group = findCoverGroup(scope, cg);
  ASSERT_NE(group, nullptr) << cg << " is not declared in its scope";
  EXPECT_EQ(group->getParent(), scope);
  const hldb::CoverPoint *const point = hldb::findByName<hldb::CoverPoint>(cp, group->getStmts());
  ASSERT_NE(point, nullptr) << cp;
  ASSERT_NE(expected, nullptr) << cp;
  EXPECT_EQ(getReferenced(point->getExpr()), expected) << cp;
}

// '@(posedge <name>)' as the coverage event of the covergroup; returns the reference to <name>.
static const hldb::RefObj *getPosedgeSignal(const hldb::CoverGroup *group) {
  const hldb::EventControl *const event = (group == nullptr) ? nullptr : group->getCoverageEvent<hldb::EventControl>();
  const hldb::Operation *const edge = (event == nullptr) ? nullptr : event->getCondition<hldb::Operation>();
  if ((edge == nullptr) || (edge->getOpType() != vpiPosedgeOp)) return nullptr;
  if ((edge->getOperands() == nullptr) || (edge->getOperands()->size() != 1)) return nullptr;
  return any_cast<hldb::RefObj>(edge->getOperands()->front());
}

static void expectClockedBy(const hldb::Scope *scope, std::string_view cg, std::string_view clock) {
  const hldb::RefObj *const signal = getPosedgeSignal(findCoverGroup(scope, cg));
  ASSERT_NE(signal, nullptr) << cg << " should be sampled at a posedge";
  EXPECT_EQ(signal->getName(), clock);
  EXPECT_NE(signal->getActual(), nullptr) << clock << " should refer to its declaration";
}

// '<cg> <inst> = new...;' -- the instance is of the covergroup declared in the same scope.
static void expectInstance(const hldb::Scope *scope, std::string_view inst, std::string_view cg) {
  ASSERT_NE(findCoverGroup(scope, cg), nullptr) << cg;
  EXPECT_EQ(getInstanceCoverGroup(scope, inst), findCoverGroup(scope, cg)) << inst;
  EXPECT_NE(getConstructorCall(scope, inst), nullptr) << inst << " should be created by new";
}

TEST_F(CovergroupDeclTest, CovergroupDefinedInPackage) {
  const hldb::Package *const scope = hldb::findByName<hldb::Package>("scope_pkg", m_design->getAllPackages());
  ASSERT_NE(scope, nullptr);
  const hldb::CoverGroup *const group = findCoverGroup(scope, "cg_in_package");
  ASSERT_NE(group, nullptr);
  const hldb::IODecl *const formal = hldb::findByName<hldb::IODecl>("v", group->getIODecls());
  ASSERT_NE(formal, nullptr);
  EXPECT_EQ(formal->getDirection(), vpiRef);
  expectCovergroupInScope(scope, "cg_in_package", "cp_package", formal);
}

// 'scope_pkg::cg_in_package inst_pkg = new(v_mod);' -- the package's covergroup, used in a module.
TEST_F(CovergroupDeclTest, PackageCovergroupInstantiatedInModule) {
  const hldb::Package *const package = hldb::findByName<hldb::Package>("scope_pkg", m_design->getAllPackages());
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("scope_mod", m_design->getAllModules());
  ASSERT_NE(findCoverGroup(package, "cg_in_package"), nullptr);
  EXPECT_EQ(getInstanceCoverGroup(mod, "inst_pkg"), findCoverGroup(package, "cg_in_package"));
  const std::vector<const hldb::Any *> actuals = getConstructorActuals(mod, "inst_pkg");
  ASSERT_EQ(actuals.size(), 1u);
  ASSERT_NE(findVariable(mod, "v_mod"), nullptr);
  EXPECT_EQ(getReferenced(actuals[0]), findVariable(mod, "v_mod"));
}

TEST_F(CovergroupDeclTest, CovergroupDefinedInModule) {
  const hldb::Module *const scope = hldb::findByDefName<hldb::Module>("scope_mod", m_design->getAllModules());
  ASSERT_NE(scope, nullptr);
  expectCovergroupInScope(scope, "cg_in_module", "cp_module", findVariable(scope, "a_mod"));
  expectClockedBy(scope, "cg_in_module", "clk");
  expectInstance(scope, "inst_mod", "cg_in_module");
}

TEST_F(CovergroupDeclTest, CovergroupDefinedInProgram) {
  const hldb::Program *const scope = hldb::findByDefName<hldb::Program>("scope_prog", m_design->getAllPrograms());
  ASSERT_NE(scope, nullptr);
  expectCovergroupInScope(scope, "cg_in_program", "cp_program", findVariable(scope, "a_prog"));
  expectClockedBy(scope, "cg_in_program", "clk");
  expectInstance(scope, "inst_prog", "cg_in_program");
}

TEST_F(CovergroupDeclTest, CovergroupDefinedInInterface) {
  const hldb::Interface *const scope = hldb::findByDefName<hldb::Interface>("scope_intf", m_design->getAllInterfaces());
  ASSERT_NE(scope, nullptr);
  expectCovergroupInScope(scope, "cg_in_interface", "cp_interface", findVariable(scope, "a_intf"));
  expectClockedBy(scope, "cg_in_interface", "clk");
  expectInstance(scope, "inst_intf", "cg_in_interface");
}

TEST_F(CovergroupDeclTest, CovergroupDefinedInChecker) {
  const hldb::CheckerDecl *scope = nullptr;
  ASSERT_NE(m_design->getUnits(), nullptr);
  for (const hldb::Unit *const unit : *m_design->getUnits()) {
    if (scope == nullptr) scope = hldb::findByName<hldb::CheckerDecl>("scope_chk", unit->getCheckerDecls());
  }
  ASSERT_NE(scope, nullptr);
  const hldb::CoverGroup *const group = findCoverGroup(scope, "cg_in_checker");
  ASSERT_NE(group, nullptr);
  EXPECT_EQ(group->getParent(), scope);
  const hldb::CoverPoint *const point = hldb::findByName<hldb::CoverPoint>("cp_checker", group->getStmts());
  ASSERT_NE(point, nullptr);
  ASSERT_NE(getReferenced(point->getExpr()), nullptr) << "a_chk should refer to the checker's formal";
  EXPECT_EQ(getReferenced(point->getExpr())->getName(), std::string_view("a_chk"));
  expectClockedBy(scope, "cg_in_checker", "clk");
  expectInstance(scope, "inst_chk", "cg_in_checker");
}

TEST_F(CovergroupDeclTest, CovergroupDefinedInClass) {
  const hldb::ClassDefn *scope = nullptr;
  ASSERT_NE(m_design->getUnits(), nullptr);
  for (const hldb::Unit *const unit : *m_design->getUnits()) {
    if (scope == nullptr) scope = hldb::findByName<hldb::ClassDefn>("scope_class", unit->getClassDefns());
  }
  ASSERT_NE(scope, nullptr);
  expectCovergroupInScope(scope, "cg_in_class", "cp_class", findVariable(scope, "a_class"));
}

// --- IEEE 1800-2023 19.3: the formal arguments of a covergroup ----
// "When the covergroup specifies a list of formal arguments, its instances shall provide to the
// new operator all the actual arguments that are not defaulted." A call that omits an argument
// without a default is illegal; 19--error_rules.sv has that case.

static const hldb::Module *getFormals(const hldb::Design *design) {
  return hldb::findByDefName<hldb::Module>("cg_formals", design->getAllModules());
}

// 'covergroup cg_defaulted(int lo, int hi = 10);' -- only hi has a default, and the bin of cp_range
// uses both formals.
TEST_F(CovergroupDeclTest, CovergroupFormalKeepsItsDefault) {
  const hldb::CoverGroup *const group = findCoverGroup(getFormals(m_design), "cg_defaulted");
  ASSERT_NE(group, nullptr);
  ASSERT_NE(group->getIODecls(), nullptr);
  ASSERT_EQ(group->getIODecls()->size(), 2u);
  const hldb::IODecl *const lo = group->getIODecls()->at(0);
  const hldb::IODecl *const hi = group->getIODecls()->at(1);
  EXPECT_EQ(lo->getName(), std::string_view("lo"));
  EXPECT_EQ(lo->getExpr(), nullptr);
  EXPECT_EQ(hi->getName(), std::string_view("hi"));
  ASSERT_NE(hi->getExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(hi->getExpr<hldb::Constant>()->getDecompile(), std::string_view("10"));

  const hldb::CoverBin *const bin = firstBin(hldb::findByName<hldb::CoverPoint>("cp_range", group->getStmts()));
  ASSERT_NE(bin, nullptr);
  const hldb::Operation *const list = bin->getValue<hldb::Operation>();
  ASSERT_NE(list, nullptr);
  ASSERT_NE(list->getOperands(), nullptr);
  ASSERT_EQ(list->getOperands()->size(), 1u);
  const hldb::Range *const range = any_cast<hldb::Range>(list->getOperands()->front());
  ASSERT_NE(range, nullptr);
  EXPECT_EQ(getReferenced(range->getLeftExpr()), lo);
  EXPECT_EQ(getReferenced(range->getRightExpr()), hi);
}

// 'cg_defaulted inst_omitted = new(1);' -- legal: hi takes its default.
TEST_F(CovergroupDeclTest, InstanceMayOmitDefaultedActual) {
  expectInstance(getFormals(m_design), "inst_omitted", "cg_defaulted");
  const std::vector<const hldb::Any *> actuals = getConstructorActuals(getFormals(m_design), "inst_omitted");
  ASSERT_EQ(actuals.size(), 1u);
  ASSERT_NE(any_cast<hldb::Constant>(actuals[0]), nullptr);
  EXPECT_EQ(any_cast<hldb::Constant>(actuals[0])->getDecompile(), std::string_view("1"));
}

// 'cg_defaulted inst_all = new(2, 20);'
TEST_F(CovergroupDeclTest, InstanceProvidesEveryActual) {
  expectInstance(getFormals(m_design), "inst_all", "cg_defaulted");
  const std::vector<const hldb::Any *> actuals = getConstructorActuals(getFormals(m_design), "inst_all");
  ASSERT_EQ(actuals.size(), 2u);
  ASSERT_NE(any_cast<hldb::Constant>(actuals[0]), nullptr);
  EXPECT_EQ(any_cast<hldb::Constant>(actuals[0])->getDecompile(), std::string_view("2"));
  ASSERT_NE(any_cast<hldb::Constant>(actuals[1]), nullptr);
  EXPECT_EQ(any_cast<hldb::Constant>(actuals[1])->getDecompile(), std::string_view("20"));
}

// "A clocking event may refer to arguments of the covergroup."
// 'covergroup cg_event_formal(ref logic ck) @(posedge ck);'
TEST_F(CovergroupDeclTest, ClockingEventRefersToCovergroupFormal) {
  const hldb::CoverGroup *const group = findCoverGroup(getFormals(m_design), "cg_event_formal");
  ASSERT_NE(group, nullptr);
  const hldb::IODecl *const formal = hldb::findByName<hldb::IODecl>("ck", group->getIODecls());
  ASSERT_NE(formal, nullptr);
  EXPECT_EQ(formal->getDirection(), vpiRef);
  ASSERT_NE(getPosedgeSignal(group), nullptr);
  EXPECT_EQ(getPosedgeSignal(group)->getActual(), formal);
  EXPECT_NE(hldb::findByName<hldb::CoverPoint>("cp_ev", group->getStmts()), nullptr);
}

// 'cg_event_formal inst_event = new(ck_f);' -- the clock is chosen by the instance.
TEST_F(CovergroupDeclTest, InstanceConnectsSignalToClockFormal) {
  const hldb::Module *const mod = getFormals(m_design);
  expectInstance(mod, "inst_event", "cg_event_formal");
  const std::vector<const hldb::Any *> actuals = getConstructorActuals(mod, "inst_event");
  ASSERT_EQ(actuals.size(), 1u);
  ASSERT_NE(findVariable(mod, "ck_f"), nullptr);
  EXPECT_EQ(getReferenced(actuals[0]), findVariable(mod, "ck_f"));
}

// --- IEEE 1800-2023 19.3: what a coverage point covers ----
// "A covergroup can contain one or more coverage points. A coverage point can cover a variable or
// an expression."

static const hldb::CoverPoint *getExpressionPoint(const hldb::Design *design, std::string_view name) {
  const hldb::CoverGroup *const group = findCoverGroup(getFormals(design), "cg_expressions");
  return (group == nullptr) ? nullptr : hldb::findByName<hldb::CoverPoint>(name, group->getStmts());
}

TEST_F(CovergroupDeclTest, CovergroupContainsSeveralCoverpoints) {
  const hldb::CoverGroup *const group = findCoverGroup(getFormals(m_design), "cg_expressions");
  ASSERT_NE(group, nullptr);
  EXPECT_EQ(countType<hldb::CoverPoint>(group->getStmts()), 4u);
}

// 'cp_var : coverpoint v_f;'
TEST_F(CovergroupDeclTest, CoverpointCoversVariable) {
  const hldb::CoverPoint *const point = getExpressionPoint(m_design, "cp_var");
  ASSERT_NE(point, nullptr);
  ASSERT_NE(findVariable(getFormals(m_design), "v_f"), nullptr);
  EXPECT_EQ(getReferenced(point->getExpr()), findVariable(getFormals(m_design), "v_f"));
}

// 'cp_sum : coverpoint v_f + w_f;'
TEST_F(CovergroupDeclTest, CoverpointCoversBinaryExpression) {
  const hldb::CoverPoint *const point = getExpressionPoint(m_design, "cp_sum");
  ASSERT_NE(point, nullptr);
  const hldb::Operation *const sum = point->getExpr<hldb::Operation>();
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->getOpType(), vpiAddOp);
  ASSERT_NE(sum->getOperands(), nullptr);
  ASSERT_EQ(sum->getOperands()->size(), 2u);
  ASSERT_NE(findVariable(getFormals(m_design), "v_f"), nullptr);
  ASSERT_NE(findVariable(getFormals(m_design), "w_f"), nullptr);
  EXPECT_EQ(getReferenced(sum->getOperands()->at(0)), findVariable(getFormals(m_design), "v_f"));
  EXPECT_EQ(getReferenced(sum->getOperands()->at(1)), findVariable(getFormals(m_design), "w_f"));
}

// 'cp_part : coverpoint w_f[7:4];'
TEST_F(CovergroupDeclTest, CoverpointCoversPartSelect) {
  const hldb::CoverPoint *const point = getExpressionPoint(m_design, "cp_part");
  ASSERT_NE(point, nullptr);
  const hldb::PartSelect *const part = point->getExpr<hldb::PartSelect>();
  ASSERT_NE(part, nullptr);
  ASSERT_NE(findVariable(getFormals(m_design), "w_f"), nullptr);
  EXPECT_EQ(getReferenced(part->getPrefix()), findVariable(getFormals(m_design), "w_f"));
  ASSERT_NE(part->getRange(), nullptr);
  ASSERT_NE(part->getRange()->getLeftExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(part->getRange()->getLeftExpr<hldb::Constant>()->getDecompile(), std::string_view("7"));
  ASSERT_NE(part->getRange()->getRightExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(part->getRange()->getRightExpr<hldb::Constant>()->getDecompile(), std::string_view("4"));
}

// 'cp_cat : coverpoint {ck_f, v_f[0]};'
TEST_F(CovergroupDeclTest, CoverpointCoversConcatenation) {
  const hldb::CoverPoint *const point = getExpressionPoint(m_design, "cp_cat");
  ASSERT_NE(point, nullptr);
  const hldb::Operation *const concat = point->getExpr<hldb::Operation>();
  ASSERT_NE(concat, nullptr);
  EXPECT_EQ(concat->getOpType(), vpiConcatOp);
  ASSERT_NE(concat->getOperands(), nullptr);
  ASSERT_EQ(concat->getOperands()->size(), 2u);
  ASSERT_NE(findVariable(getFormals(m_design), "ck_f"), nullptr);
  EXPECT_EQ(getReferenced(concat->getOperands()->at(0)), findVariable(getFormals(m_design), "ck_f"));
  const hldb::BitSelect *const bit = any_cast<hldb::BitSelect>(concat->getOperands()->at(1));
  ASSERT_NE(bit, nullptr);
  ASSERT_NE(findVariable(getFormals(m_design), "v_f"), nullptr);
  EXPECT_EQ(getReferenced(bit->getPrefix()), findVariable(getFormals(m_design), "v_f"));
  ASSERT_NE(bit->getIndex<hldb::Constant>(), nullptr);
  EXPECT_EQ(bit->getIndex<hldb::Constant>()->getDecompile(), std::string_view("0"));
}

// dut.sv holds legal code only.
TEST_F(CovergroupDeclTest, LegalCovergroupsCompileWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// --- IEEE 1800-2023 19.4: covergroups embedded in classes ----

static const hldb::ClassDefn *findUnitClass(const hldb::Design *design, std::string_view name) {
  if (design->getUnits() == nullptr) return nullptr;
  for (const hldb::Unit *const unit : *design->getUnits()) {
    const hldb::ClassDefn *const defn = hldb::findByName<hldb::ClassDefn>(name, unit->getClassDefns());
    if (defn != nullptr) return defn;
  }
  return nullptr;
}

// "An embedded covergroup can define a coverage model for protected and local class properties
// without any changes to the class data encapsulation."
// 'cp_local : coverpoint m_local iff (m_guard);' -- m_local and m_guard are local and stay local.
TEST_F(CovergroupDeclTest, EmbeddedCovergroupCoversLocalProperty) {
  const hldb::ClassDefn *const scope = findUnitClass(m_design, "hidden_class");
  ASSERT_NE(scope, nullptr);
  const hldb::Variable *const local = findVariable(scope, "m_local");
  const hldb::Variable *const guard = findVariable(scope, "m_guard");
  ASSERT_NE(local, nullptr);
  ASSERT_NE(guard, nullptr);
  EXPECT_EQ(local->getVisibility(), vpiLocalVis);
  EXPECT_EQ(guard->getVisibility(), vpiLocalVis);
  expectCovergroupInScope(scope, "cg_hidden", "cp_local", local);
  const hldb::CoverGroup *const group = findCoverGroup(scope, "cg_hidden");
  ASSERT_NE(group, nullptr);
  const hldb::CoverPoint *const point = findCP(group->getStmts(), "cp_local");
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(getReferenced(point->getCondition()), guard);
}

// 'cp_protected : coverpoint m_protected;'
TEST_F(CovergroupDeclTest, EmbeddedCovergroupCoversProtectedProperty) {
  const hldb::ClassDefn *const scope = findUnitClass(m_design, "hidden_class");
  ASSERT_NE(scope, nullptr);
  const hldb::Variable *const property = findVariable(scope, "m_protected");
  ASSERT_NE(property, nullptr);
  EXPECT_EQ(property->getVisibility(), vpiProtectedVis);
  expectCovergroupInScope(scope, "cg_hidden", "cp_protected", property);
}

// 'cx_hidden : cross m_local, m_protected;'
TEST_F(CovergroupDeclTest, EmbeddedCovergroupCrossesHiddenProperties) {
  const hldb::ClassDefn *const scope = findUnitClass(m_design, "hidden_class");
  const hldb::CoverGroup *const group = findCoverGroup(scope, "cg_hidden");
  ASSERT_NE(group, nullptr);
  const hldb::CoverCross *const cross = findCX(group->getStmts(), "cx_hidden");
  ASSERT_NE(cross, nullptr);
  ASSERT_NE(cross->getCrossItems(), nullptr);
  ASSERT_EQ(cross->getCrossItems()->size(), 2u);
  ASSERT_NE(findVariable(scope, "m_local"), nullptr);
  ASSERT_NE(findVariable(scope, "m_protected"), nullptr);
  EXPECT_EQ(cross->getCrossItems()->at(0)->getActual(), findVariable(scope, "m_local"));
  EXPECT_EQ(cross->getCrossItems()->at(1)->getActual(), findVariable(scope, "m_protected"));
}

// "A class can have more than one covergroup." Each has its own clocking event.
TEST_F(CovergroupDeclTest, ClassHasTwoCovergroups) {
  const hldb::ClassDefn *const scope = findUnitClass(m_design, "two_class");
  ASSERT_NE(scope, nullptr);
  ASSERT_NE(scope->getCoverGroups(), nullptr);
  EXPECT_EQ(scope->getCoverGroups()->size(), 2u);
  expectCovergroupInScope(scope, "cv1", "cp_x", findVariable(scope, "m_x"));
  expectCovergroupInScope(scope, "cv2", "cp_z", findVariable(scope, "m_z"));
  expectClockedBy(scope, "cv1", "m_clk");
  expectClockedBy(scope, "cv2", "m_e");
}

// The left-hand sides of the '<covergroup> = new;' statements in the constructor of the class.
static std::vector<const hldb::RefObj *> getCreatedCovergroups(const hldb::ClassDefn *scope) {
  std::vector<const hldb::RefObj *> created;
  const hldb::Function *const constructor =
      (scope == nullptr) ? nullptr : hldb::findByName<hldb::Function>("new", scope->getMethods());
  const hldb::Begin *const body = (constructor == nullptr) ? nullptr : constructor->getStmt<hldb::Begin>();
  if ((body == nullptr) || (body->getStmts() == nullptr)) return created;
  for (const hldb::Any *const stmt : *body->getStmts()) {
    const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(stmt);
    if ((assignment == nullptr) || (assignment->getRhs() == nullptr)) continue;
    if (assignment->getRhs()->getName() != "new") continue;
    created.emplace_back(assignment->getLhs<hldb::RefObj>());
  }
  return created;
}

// "An embedded coverage group may be instantiated in the new() method of the covergroup's parent
// class by assigning the result of the new() operator to the covergroup variable."
TEST_F(CovergroupDeclTest, ConstructorAssignsNewToEachCovergroup) {
  const std::vector<const hldb::RefObj *> created = getCreatedCovergroups(findUnitClass(m_design, "two_class"));
  ASSERT_EQ(created.size(), 2u);
  ASSERT_NE(created[0], nullptr);
  ASSERT_NE(created[1], nullptr);
  EXPECT_EQ(created[0]->getName(), std::string_view("cv1"));
  EXPECT_EQ(created[1]->getName(), std::string_view("cv2"));
}

// "An embedded covergroup declaration declares an anonymous covergroup type and an instance
// variable of the anonymous type. The covergroup_identifier defines the name of the instance
// variable."
TEST_F(CovergroupDeclTest, EmbeddedCovergroupNameIsInstanceVariable) {
  GTEST_SKIP() << "known gap: an embedded covergroup does not declare its instance variable, so neither name in "
                  "'cv1 = new; cv2 = new;' in the constructor of the class resolves (IEEE 1800-2023 19.4)";
  const hldb::ClassDefn *const scope = findUnitClass(m_design, "two_class");
  const std::vector<const hldb::RefObj *> created = getCreatedCovergroups(scope);
  ASSERT_EQ(created.size(), 2u);
  for (const hldb::RefObj *const name : created) {
    ASSERT_NE(name, nullptr);
    const hldb::Variable *const instance = findVariable(scope, name->getName());
    ASSERT_NE(instance, nullptr) << name->getName();
    EXPECT_EQ(name->getActual(), instance);
    ASSERT_NE(findCoverGroup(scope, name->getName()), nullptr);
    EXPECT_EQ(getInstanceCoverGroup(scope, name->getName()), findCoverGroup(scope, name->getName()));
  }
}

// --- IEEE 1800-2023 19.5: coverpoint expressions and data types ----

static const hldb::Module *getPointModule(const hldb::Design *design) {
  return hldb::findByDefName<hldb::Module>("point_mod", design->getAllModules());
}

static const hldb::CoverPoint *getTypedPoint(const hldb::Design *design, std::string_view name) {
  const hldb::CoverGroup *const group = findCoverGroup(getPointModule(design), "cg_points");
  return (group == nullptr) ? nullptr : hldb::findByName<hldb::CoverPoint>(name, group->getStmts());
}

static const hldb::Typespec *getPointType(const hldb::CoverPoint *point) {
  return ((point == nullptr) || (point->getTypespec() == nullptr)) ? nullptr : point->getTypespec()->getActual();
}

// "It shall be legal for the expression to make access through a virtual interface (see 25.9)."
// 'cp_vif : coverpoint vif.vif_sig;'
TEST_F(CovergroupDeclTest, CoverpointReadsThroughVirtualInterface) {
  const hldb::CoverPoint *const point = getTypedPoint(m_design, "cp_vif");
  ASSERT_NE(point, nullptr);
  const hldb::RefObj *const path = point->getExpr<hldb::RefObj>();
  ASSERT_NE(path, nullptr);
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  ASSERT_NE(findVariable(getPointModule(m_design), "vif"), nullptr);
  EXPECT_EQ(getReferenced(path->getPathElems()->at(0)), findVariable(getPointModule(m_design), "vif"));
  const hldb::Interface *const intf = hldb::findByDefName<hldb::Interface>("point_intf", m_design->getAllInterfaces());
  ASSERT_NE(findVariable(intf, "vif_sig"), nullptr);
  EXPECT_EQ(getReferenced(path->getPathElems()->at(1)), findVariable(intf, "vif_sig"));
}

// "A coverage point can sample the values that correspond to a particular scheduling region ... by
// specifying a clocking block signal." 'cp_cb : coverpoint cb_pt.v_cb;' denotes the signal of the
// clocking block, not the variable v_cb of the module.
TEST_F(CovergroupDeclTest, CoverpointDenotesClockingBlockSignal) {
  const hldb::CoverPoint *const point = getTypedPoint(m_design, "cp_cb");
  ASSERT_NE(point, nullptr);
  const hldb::RefObj *const path = point->getExpr<hldb::RefObj>();
  ASSERT_NE(path, nullptr);
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  const hldb::Any *const block = getReferenced(path->getPathElems()->at(0));
  ASSERT_NE(block, nullptr);
  EXPECT_EQ(block->getAnyType(), hldb::AnyType::ClockingBlock);
  EXPECT_EQ(block->getName(), std::string_view("cb_pt"));
  const hldb::Any *const signal = getReferenced(path->getPathElems()->at(1));
  ASSERT_NE(signal, nullptr);
  EXPECT_EQ(signal->getAnyType(), hldb::AnyType::ClockingIODecl);
  EXPECT_EQ(signal->getName(), std::string_view("v_cb"));
}

// "A data type for the coverpoint may be specified explicitly or implicitly in
// data_type_or_implicit." 'bit [3:0] cp_bit : coverpoint v_wide;' -- narrower than v_wide.
TEST_F(CovergroupDeclTest, CoverpointHasExplicitIntegralType) {
  const hldb::CoverPoint *const point = getTypedPoint(m_design, "cp_bit");
  ASSERT_NE(point, nullptr);
  const hldb::BitTypespec *const type = any_cast<hldb::BitTypespec>(getPointType(point));
  ASSERT_NE(type, nullptr);
  ASSERT_NE(type->getRanges(), nullptr);
  ASSERT_EQ(type->getRanges()->size(), 1u);
  ASSERT_NE(type->getRanges()->front()->getLeftExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(type->getRanges()->front()->getLeftExpr<hldb::Constant>()->getDecompile(), std::string_view("3"));
  ASSERT_NE(type->getRanges()->front()->getRightExpr<hldb::Constant>(), nullptr);
  EXPECT_EQ(type->getRanges()->front()->getRightExpr<hldb::Constant>()->getDecompile(), std::string_view("0"));
  ASSERT_NE(findVariable(getPointModule(m_design), "v_wide"), nullptr);
  EXPECT_EQ(getReferenced(point->getExpr()), findVariable(getPointModule(m_design), "v_wide"));
}

// 'signed [3:0] cp_implicit : coverpoint v_wide;' -- an implicit data type is logic.
TEST_F(CovergroupDeclTest, CoverpointHasImplicitType) {
  const hldb::CoverPoint *const point = getTypedPoint(m_design, "cp_implicit");
  ASSERT_NE(point, nullptr);
  const hldb::LogicTypespec *const type = any_cast<hldb::LogicTypespec>(getPointType(point));
  ASSERT_NE(type, nullptr);
  EXPECT_TRUE(type->getSigned());
  ASSERT_NE(type->getRanges(), nullptr);
  ASSERT_EQ(type->getRanges()->size(), 1u);
  const hldb::Constant *const left = type->getRanges()->front()->getLeftExpr<hldb::Constant>();
  const hldb::Constant *const right = type->getRanges()->front()->getRightExpr<hldb::Constant>();
  ASSERT_NE(left, nullptr);
  ASSERT_NE(right, nullptr);
  EXPECT_EQ(left->getDecompile(), std::string_view("3"));
  EXPECT_EQ(right->getDecompile(), std::string_view("0"));
}

// 'real cp_real : coverpoint r_pt { bins z = {[0.0:1.0]}; }' -- a real coverpoint with the
// explicit bins that it needs.
TEST_F(CovergroupDeclTest, CoverpointHasRealTypeAndExplicitBins) {
  const hldb::CoverPoint *const point = getTypedPoint(m_design, "cp_real");
  ASSERT_NE(point, nullptr);
  ASSERT_NE(getPointType(point), nullptr);
  EXPECT_EQ(getPointType(point)->getAnyType(), hldb::AnyType::RealTypespec);
  ASSERT_NE(findVariable(getPointModule(m_design), "r_pt"), nullptr);
  EXPECT_EQ(getReferenced(point->getExpr()), findVariable(getPointModule(m_design), "r_pt"));
  EXPECT_EQ(countBins(point), 1u);
}

// "If no data type is specified, then the inferred data type for the coverpoint shall be the
// self-determined type of the coverpoint expression." 'cp_var : coverpoint v_f;' with 'int v_f'.
TEST_F(CovergroupDeclTest, CoverpointTypeIsInferredFromExpression) {
  GTEST_SKIP() << "known gap: a coverpoint without a data type gets a 1-bit logic type, not the type of its "
                  "expression: 'cp_var : coverpoint v_f;' with 'int v_f' should be int (IEEE 1800-2023 19.5)";
  const hldb::CoverPoint *const point = getExpressionPoint(m_design, "cp_var");
  ASSERT_NE(point, nullptr);
  ASSERT_NE(getPointType(point), nullptr);
  EXPECT_EQ(getPointType(point)->getAnyType(), hldb::AnyType::IntTypespec);
}

// "The initializers for such instance constants shall appear before the referring covergroup
// constructor call in the class constructor." 'm_lim = 5; cg_const = new;' is legal, and the bin
// range [0:m_lim] refers to the constant.
TEST_F(CovergroupDeclTest, BinRefersToInstanceConstantInitializedBeforeNew) {
  const hldb::ClassDefn *const scope = findUnitClass(m_design, "constant_class");
  const hldb::Variable *const constant = findVariable(scope, "m_lim");
  ASSERT_NE(constant, nullptr);
  EXPECT_TRUE(constant->getConstantVariable());
  expectCovergroupInScope(scope, "cg_const", "cp_const", findVariable(scope, "m_a"));
  const hldb::CoverGroup *const group = findCoverGroup(scope, "cg_const");
  ASSERT_NE(group, nullptr);
  const hldb::CoverBin *const bin = firstBin(findCP(group->getStmts(), "cp_const"));
  ASSERT_NE(bin, nullptr);
  const hldb::Operation *const list = bin->getValue<hldb::Operation>();
  ASSERT_NE(list, nullptr);
  ASSERT_NE(list->getOperands(), nullptr);
  ASSERT_EQ(list->getOperands()->size(), 1u);
  const hldb::Range *const range = any_cast<hldb::Range>(list->getOperands()->front());
  ASSERT_NE(range, nullptr);
  EXPECT_EQ(getReferenced(range->getRightExpr()), constant);

  const hldb::Function *const constructor = hldb::findByName<hldb::Function>("new", scope->getMethods());
  ASSERT_NE(constructor, nullptr);
  const hldb::Begin *const body = constructor->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);
  const hldb::Assignment *const initializer = any_cast<hldb::Assignment>(body->getStmts()->at(0));
  ASSERT_NE(initializer, nullptr);
  EXPECT_EQ(getReferenced(initializer->getLhs()), constant);
  EXPECT_EQ(getCreatedCovergroups(scope).size(), 1u);
}

// --- IEEE 1800-2023 19.5.1 to 19.5.6: bins for values and transitions ----

static const hldb::CoverBin *getBin(const hldb::Design *design, std::string_view cg, std::string_view cp,
                                    std::string_view bin) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("bins_mod", design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, cg);
  if (group == nullptr) return nullptr;
  const hldb::CoverPoint *const point = hldb::findByName<hldb::CoverPoint>(cp, group->getStmts());
  if (point == nullptr) return nullptr;
  EXPECT_NE(getReferenced(point->getExpr()), nullptr) << "the variable of coverpoint " << cp << " does not resolve";
  return hldb::findByName<hldb::CoverBin>(bin, point->getStmts());
}

using Texts = std::vector<std::string_view>;

// The constants in a list of values, in order; the two ends of a range count as two constants.
static Texts getConstants(const hldb::Any *value) {
  Texts texts;
  const hldb::Operation *const list = any_cast<hldb::Operation>(value);
  if ((list == nullptr) || (list->getOperands() == nullptr)) return texts;
  for (const hldb::Any *const operand : *list->getOperands()) {
    const hldb::Range *const range = any_cast<hldb::Range>(operand);
    if (range == nullptr) {
      const hldb::Constant *const constant = any_cast<hldb::Constant>(operand);
      texts.emplace_back((constant == nullptr) ? std::string_view("<other>") : constant->getDecompile());
    } else {
      for (const hldb::Any *const end : {range->getLeftExpr(), range->getRightExpr()}) {
        const hldb::Constant *const constant = any_cast<hldb::Constant>(end);
        texts.emplace_back((constant == nullptr) ? std::string_view("<other>") : constant->getDecompile());
      }
    }
  }
  return texts;
}

// The declaration that a bin takes its values from, in 'bins b = name'.
static const hldb::Any *getBinSource(const hldb::CoverBin *bin) {
  const hldb::Any *value = (bin == nullptr) ? nullptr : bin->getValue();
  const hldb::Operation *const list = any_cast<hldb::Operation>(value);
  if ((list != nullptr) && (list->getOperands() != nullptr) && (list->getOperands()->size() == 1u)) {
    value = list->getOperands()->front();
  }
  return getReferenced(value);
}

// The constants of each step of a transition 'a => b => ...', in order.
static std::vector<Texts> getSteps(const hldb::CoverBin *bin) {
  std::vector<Texts> steps;
  const hldb::Operation *const value = (bin == nullptr) ? nullptr : bin->getValue<hldb::Operation>();
  if ((value == nullptr) || (value->getOperands() == nullptr)) return steps;
  for (const hldb::Any *const step : *value->getOperands()) steps.emplace_back(getConstants(step));
  return steps;
}

// "It shall be legal to use the $ primary in a covergroup_value_range."
// 'bins upper = {[1000:$]};' and 'bins lower = {[$:5]};'
TEST_F(CovergroupDeclTest, BinRangeUsesDollar) {
  const hldb::CoverBin *const upper = getBin(m_design, "cg_values", "cp_values", "upper");
  const hldb::CoverBin *const lower = getBin(m_design, "cg_values", "cp_values", "lower");
  ASSERT_NE(upper, nullptr);
  ASSERT_NE(lower, nullptr);
  EXPECT_EQ(getConstants(upper->getValue()), (Texts{"1000", "$"}));
  EXPECT_EQ(getConstants(lower->getValue()), (Texts{"$", "5"}));
}

// "Duplicate values are retained; thus the same value can be assigned to multiple bins."
// 'bins repeated[] = {200, 201, 201};'
TEST_F(CovergroupDeclTest, BinKeepsDuplicateValues) {
  const hldb::CoverBin *const bin = getBin(m_design, "cg_values", "cp_values", "repeated");
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(getConstants(bin->getValue()), (Texts{"200", "201", "201"}));
}

// 19.5.1.1: "In the expression, the name item shall be used to represent the candidate value."
// 'bins hi_half = {[4'h0:4'hF]} with (item > 7);' in cg_extra.
TEST_F(CovergroupDeclTest, WithClauseItemIsCandidateValue) {
  GTEST_SKIP() << "known gap: the name item in the with clause of a bin, as in "
                  "'bins hi_half = {[4'h0:4'hF]} with (item > 7);', does not resolve (IEEE 1800-2023 19.5.1.1)";
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cg_extra", m_design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, "cg_bins");
  ASSERT_NE(group, nullptr);
  const hldb::CoverBin *const bin = firstBin(findCP(group->getStmts(), "cp_with"));
  ASSERT_NE(bin, nullptr);
  const hldb::Operation *const with = bin->getWith<hldb::Operation>();
  ASSERT_NE(with, nullptr);
  ASSERT_NE(with->getOperands(), nullptr);
  ASSERT_EQ(with->getOperands()->size(), 2u);
  EXPECT_NE(getReferenced(with->getOperands()->at(0)), nullptr);
}

// 19.5.1.1: "The name of the coverpoint itself may be used in place of the covergroup_range_list to
// denote all values of the coverpoint." 'bins own[] = cp_own with (item > 1);'
TEST_F(CovergroupDeclTest, CoverpointNameReplacesRangeList) {
  GTEST_SKIP() << "known gap: in 'cp_own : coverpoint v { bins own[] = cp_own with (item > 1); }' the coverpoint "
                  "name is lost: the bin has a with clause but no value (IEEE 1800-2023 19.5.1.1)";
  const hldb::CoverBin *const bin = getBin(m_design, "cg_values", "cp_own", "own");
  ASSERT_NE(bin, nullptr);
  EXPECT_NE(bin->getWith(), nullptr);
  ASSERT_NE(getBinSource(bin), nullptr);
  EXPECT_EQ(getBinSource(bin), bin->getParent());
}

// 19.5.1.2: "Any array whose element type is assignment compatible with the coverpoint type is
// permitted, with the exception that associative arrays are not permitted." 'bins from_queue[] = q_set;' and 'bins
// from_array = f_set;'
TEST_F(CovergroupDeclTest, BinValuesComeFromArray) {
  GTEST_SKIP() << "known gap: the array expression of a bin is lost: with a covergroup argument 'int q_set[$]', "
                  "'bins from_queue[] = q_set;' has no value (IEEE 1800-2023 19.5.1.2)";
  const hldb::CoverBin *const queue = getBin(m_design, "cg_sets", "cp_sets", "from_queue");
  const hldb::CoverBin *const array = getBin(m_design, "cg_sets", "cp_sets", "from_array");
  ASSERT_NE(queue, nullptr);
  ASSERT_NE(array, nullptr);
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("bins_mod", m_design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, "cg_sets");
  ASSERT_NE(group, nullptr);
  ASSERT_NE(getBinSource(queue), nullptr);
  EXPECT_EQ(getBinSource(queue), hldb::findByName<hldb::IODecl>("q_set", group->getIODecls()));
  ASSERT_NE(getBinSource(array), nullptr);
  EXPECT_EQ(getBinSource(array), hldb::findByName<hldb::IODecl>("f_set", group->getIODecls()));
}

// 19.5.2: "A trans_list specifies one or more sets of ordered value transitions of the coverage point."
// 'bins steps = (1 => 2 => 3);'
TEST_F(CovergroupDeclTest, TransitionBinKeepsSequence) {
  const hldb::CoverBin *const bin = getBin(m_design, "cg_transitions", "cp_steps", "steps");
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getBinType(), vpiBinsTypeBins);
  EXPECT_EQ(getSteps(bin), (std::vector<Texts>{{"1"}, {"2"}, {"3"}}));
}

// 19.5.4: "A wildcard bin definition causes all x, z, or ? to be treated as wildcards for 0 or 1."
// 'wildcard bins wild_value = {4'b11??};'
TEST_F(CovergroupDeclTest, WildcardValueBin) {
  const hldb::CoverBin *const bin = getBin(m_design, "cg_wildcards", "cp_wild", "wild_value");
  ASSERT_NE(bin, nullptr);
  EXPECT_TRUE(bin->getIsWildcard());
  EXPECT_EQ(getConstants(bin->getValue()), (Texts{"4'b11??"}));
}

// 'wildcard bins wild_steps = (4'b000x => 4'b001x);'
TEST_F(CovergroupDeclTest, WildcardTransitionBin) {
  const hldb::CoverBin *const bin = getBin(m_design, "cg_wildcards", "cp_wild", "wild_steps");
  ASSERT_NE(bin, nullptr);
  EXPECT_TRUE(bin->getIsWildcard());
  EXPECT_EQ(getSteps(bin), (std::vector<Texts>{{"4'b000x"}, {"4'b001x"}}));
}

// 19.5.4: "By default, an integral value or transition bin definition can specify 4-state values."
// 'bins exact_value = {4'b10xz};' -- HLC also gives the warning that 19.5.7 requires for x and z bits.
TEST_F(CovergroupDeclTest, FourStateValueBinIsNotWildcard) {
  const hldb::CoverBin *const bin = getBin(m_design, "cg_wildcards", "cp_wild", "exact_value");
  ASSERT_NE(bin, nullptr);
  EXPECT_FALSE(bin->getIsWildcard());
  EXPECT_EQ(getConstants(bin->getValue()), (Texts{"4'b10xz"}));
}

// 'bins exact_steps = (4'b00x0 => 4'b0001);'
TEST_F(CovergroupDeclTest, FourStateTransitionBinIsNotWildcard) {
  const hldb::CoverBin *const bin = getBin(m_design, "cg_wildcards", "cp_wild", "exact_steps");
  ASSERT_NE(bin, nullptr);
  EXPECT_FALSE(bin->getIsWildcard());
  EXPECT_EQ(getSteps(bin), (std::vector<Texts>{{"4'b00x0"}, {"4'b0001"}}));
}

// 19.5.5: "A set of values or transitions associated with a coverage point can be explicitly
// excluded from coverage by specifying them as ignore_bins."
TEST_F(CovergroupDeclTest, IgnoreBinsExcludeValuesAndTransitions) {
  const hldb::CoverBin *const values = getBin(m_design, "cg_excluded", "cp_excluded", "ignored_values");
  const hldb::CoverBin *const steps = getBin(m_design, "cg_excluded", "cp_excluded", "ignored_steps");
  ASSERT_NE(values, nullptr);
  ASSERT_NE(steps, nullptr);
  EXPECT_EQ(values->getBinType(), vpiBinsTypeIgnore);
  EXPECT_EQ(getConstants(values->getValue()), (Texts{"7", "8"}));
  EXPECT_EQ(steps->getBinType(), vpiBinsTypeIgnore);
  EXPECT_EQ(getSteps(steps), (std::vector<Texts>{{"1"}, {"3"}, {"5"}}));
}

// 19.5.6: "A set of values or transitions associated with a coverage point can be marked as illegal
// by specifying them as illegal_bins."
TEST_F(CovergroupDeclTest, IllegalBinsMarkValuesAndTransitions) {
  const hldb::CoverBin *const values = getBin(m_design, "cg_excluded", "cp_excluded", "illegal_values");
  const hldb::CoverBin *const steps = getBin(m_design, "cg_excluded", "cp_excluded", "illegal_steps");
  ASSERT_NE(values, nullptr);
  ASSERT_NE(steps, nullptr);
  EXPECT_EQ(values->getBinType(), vpiBinsTypeIllegal);
  EXPECT_EQ(getConstants(values->getValue()), (Texts{"9", "10"}));
  EXPECT_EQ(steps->getBinType(), vpiBinsTypeIllegal);
  EXPECT_EQ(getSteps(steps), (std::vector<Texts>{{"4"}, {"6"}}));
}

// --- IEEE 1800-2023 19.6: cross coverage ---------------------------------

static const hldb::CoverCross *getCross(const hldb::Design *design, std::string_view cg, std::string_view cross) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cross_mod", design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, cg);
  return (group == nullptr) ? nullptr : hldb::findByName<hldb::CoverCross>(cross, group->getStmts());
}

// "A cross shall not directly include a real variable but may include coverpoints of real expressions."
// 'cx_real : cross cp_int, cp_real;' where cp_real covers 'real v_real'.
TEST_F(CovergroupDeclTest, CrossIncludesCoverpointOfRealExpression) {
  const hldb::CoverCross *const cross = getCross(m_design, "cg_real_cross", "cx_real");
  ASSERT_NE(cross, nullptr);
  ASSERT_NE(cross->getCrossItems(), nullptr);
  ASSERT_EQ(cross->getCrossItems()->size(), 2u);
  const hldb::CoverPoint *const first = cross->getCrossItems()->at(0)->getActual<hldb::CoverPoint>();
  const hldb::CoverPoint *const second = cross->getCrossItems()->at(1)->getActual<hldb::CoverPoint>();
  ASSERT_NE(first, nullptr);
  ASSERT_NE(second, nullptr);
  EXPECT_EQ(first->getName(), std::string_view("cp_int"));
  EXPECT_EQ(second->getName(), std::string_view("cp_real"));
  EXPECT_EQ(first->getParent(), cross->getParent());
  EXPECT_EQ(second->getParent(), cross->getParent());

  const hldb::Variable *const integral = any_cast<hldb::Variable>(getReferenced(first->getExpr()));
  ASSERT_NE(integral, nullptr);
  EXPECT_EQ(integral->getName(), std::string_view("v_int"));
  const hldb::Variable *const real = any_cast<hldb::Variable>(getReferenced(second->getExpr()));
  ASSERT_NE(real, nullptr);
  ASSERT_NE(real->getTypespec(), nullptr);
  EXPECT_NE(real->getTypespec()->getActual<hldb::RealTypespec>(), nullptr);
}

// "Functions declared within the cross shall not be visible outside that scope."
// Inside the cross, 'bins chosen = binsof(cp_first) intersect {next_value(limit)};' calls its function.
TEST_F(CovergroupDeclTest, CrossFunctionIsVisibleInTheCross) {
  GTEST_SKIP() << "known gap: a function declared in a cross does not resolve in the bins of the same cross, as in "
                  "'bins chosen = binsof(cp_first) intersect {next_value(limit)};' (IEEE 1800-2023 19.6)";
  const hldb::CoverCross *const cross = getCross(m_design, "cg_function_cross", "cx_function");
  ASSERT_NE(cross, nullptr);
  const hldb::Function *const function = hldb::findByName<hldb::Function>("next_value", cross->getStmts());
  ASSERT_NE(function, nullptr);
  const hldb::CoverBin *const bin = hldb::findByName<hldb::CoverBin>("chosen", cross->getStmts());
  ASSERT_NE(bin, nullptr);
  const hldb::Operation *const intersect = bin->getValue<hldb::Operation>();
  ASSERT_NE(intersect, nullptr);
  ASSERT_NE(intersect->getOperands(), nullptr);
  ASSERT_EQ(intersect->getOperands()->size(), 2u);
  const hldb::Operation *const values = any_cast<hldb::Operation>(intersect->getOperands()->at(1));
  ASSERT_NE(values, nullptr);
  ASSERT_NE(values->getOperands(), nullptr);
  ASSERT_EQ(values->getOperands()->size(), 1u);
  const hldb::TFCall *const call = any_cast<hldb::TFCall>(values->getOperands()->front());
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getTaskFunc(), function);
}

// --- IEEE 1800-2023 19.6.1 to 19.6.3: bins of a cross --------------------

static const hldb::CoverCross *getCrossWithBins(const hldb::Design *design, std::string_view cg,
                                                std::string_view cross) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cross_bins_mod", design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, cg);
  return (group == nullptr) ? nullptr : hldb::findByName<hldb::CoverCross>(cross, group->getStmts());
}

// 'binsof(point) intersect {values}', where point denotes the given coverpoint or variable.
static void expectIntersect(const hldb::Any *expr, const hldb::Any *point, const Texts &values) {
  const hldb::Operation *const intersect = any_cast<hldb::Operation>(expr);
  ASSERT_NE(intersect, nullptr);
  EXPECT_EQ(intersect->getOpType(), vpiIntersectOp);
  ASSERT_NE(intersect->getOperands(), nullptr);
  ASSERT_EQ(intersect->getOperands()->size(), 2u);
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(getReferenced(intersect->getOperands()->at(0)), point);
  EXPECT_EQ(getConstants(intersect->getOperands()->at(1)), values);
}

// The operands of an operation with the given op type, or an empty list.
static std::vector<const hldb::Any *> getOperandsOf(const hldb::Any *expr, int32_t opType) {
  const hldb::Operation *const operation = any_cast<hldb::Operation>(expr);
  if ((operation == nullptr) || (operation->getOpType() != opType) || (operation->getOperands() == nullptr)) return {};
  return {operation->getOperands()->begin(), operation->getOperands()->end()};
}

// "binsof( x ) intersect { y } denotes the bins of coverage point x whose values intersect the range
// given by y." 'bins in_values = binsof(cp_a) intersect {[1:2], 5};'
TEST_F(CovergroupDeclTest, CrossBinSelectsValuesOfCoverpoint) {
  const hldb::CoverCross *const cross = getCrossWithBins(m_design, "cg_select", "cx_select");
  const hldb::CoverBin *const bin = findCrossBin(cross, "in_values");
  ASSERT_NE(bin, nullptr);
  const hldb::CoverGroup *const group = cross->getParent<hldb::CoverGroup>();
  ASSERT_NE(group, nullptr);
  EXPECT_EQ(bin->getBinType(), vpiBinsTypeBins);
  expectIntersect(bin->getValue(), findCP(group->getStmts(), "cp_a"), {"1", "2", "5"});
}

// "! binsof( x ) intersect { y } denotes the bins of coverage point x whose values do not intersect the
// range given by y." 'bins not_in_values = ! binsof(cp_b) intersect {[3:$]};'
TEST_F(CovergroupDeclTest, CrossBinNegatesSelection) {
  const hldb::CoverCross *const cross = getCrossWithBins(m_design, "cg_select", "cx_select");
  const hldb::CoverBin *const bin = findCrossBin(cross, "not_in_values");
  ASSERT_NE(bin, nullptr);
  const hldb::CoverGroup *const group = cross->getParent<hldb::CoverGroup>();
  ASSERT_NE(group, nullptr);
  const std::vector<const hldb::Any *> negated = getOperandsOf(bin->getValue(), vpiNotOp);
  ASSERT_EQ(negated.size(), 1u);
  expectIntersect(negated[0], findCP(group->getStmts(), "cp_b"), {"3", "$"});
}

// "The bins selected can be combined with other selected bins using the logical operators && and ||."
// 'bins combined = (binsof(cp_a) intersect {1} || binsof(cp_b) intersect {2}) && ! binsof(cp_a) intersect {3};'
TEST_F(CovergroupDeclTest, CrossBinCombinesSelections) {
  const hldb::CoverCross *const cross = getCrossWithBins(m_design, "cg_select", "cx_select");
  const hldb::CoverBin *const bin = findCrossBin(cross, "combined");
  ASSERT_NE(bin, nullptr);
  const hldb::CoverGroup *const group = cross->getParent<hldb::CoverGroup>();
  ASSERT_NE(group, nullptr);
  const std::vector<const hldb::Any *> both = getOperandsOf(bin->getValue(), vpiLogAndOp);
  ASSERT_EQ(both.size(), 2u);
  const std::vector<const hldb::Any *> either = getOperandsOf(both[0], vpiLogOrOp);
  ASSERT_EQ(either.size(), 2u);
  expectIntersect(either[0], findCP(group->getStmts(), "cp_a"), {"1"});
  expectIntersect(either[1], findCP(group->getStmts(), "cp_b"), {"2"});
  const std::vector<const hldb::Any *> negated = getOperandsOf(both[1], vpiNotOp);
  ASSERT_EQ(negated.size(), 1u);
  expectIntersect(negated[0], findCP(group->getStmts(), "cp_a"), {"3"});
}

// "The binsof construct yields the bins of its expression, which can be either a coverage point
// (explicitly defined or implicitly defined for a single variable) or a coverage point bin."
// 'cx_variables : cross v_a, v_b { bins of_variable = binsof(v_a) intersect {7}; ... }'
TEST_F(CovergroupDeclTest, CrossBinSelectsValuesOfImplicitCoverpoint) {
  const hldb::CoverCross *const cross = getCrossWithBins(m_design, "cg_excluded_products", "cx_variables");
  const hldb::CoverBin *const bin = findCrossBin(cross, "of_variable");
  ASSERT_NE(bin, nullptr);
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cross_bins_mod", m_design->getAllModules());
  expectIntersect(bin->getValue(), findVariable(mod, "v_a"), {"7"});
}

// 'bins c2 = binsof(a.a2) || binsof(b.b2);' in module top, where a.a2 is bin a2 of coverpoint a.
TEST_F(CovergroupDeclTest, CrossBinSelectsBinOfCoverpoint) {
  GTEST_SKIP() << "known gap: the bin name in 'binsof(a.a2)' does not resolve to bin a2 of coverpoint a "
                  "(IEEE 1800-2023 19.6.1)";
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, "cg");
  ASSERT_NE(group, nullptr);
  const hldb::CoverBin *const bin = findCrossBin(findCX(group->getStmts(), "c"), "c2");
  ASSERT_NE(bin, nullptr);
  const std::vector<const hldb::Any *> either = getOperandsOf(bin->getValue(), vpiLogOrOp);
  ASSERT_EQ(either.size(), 2u);
  const hldb::RefObj *const path = getBinsof(either[0]);
  ASSERT_NE(path, nullptr);
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u);
  const hldb::CoverPoint *const point = findCP(group->getStmts(), "a");
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(getReferenced(path->getPathElems()->at(0)), point);
  const hldb::CoverBin *const selected = hldb::findByName<hldb::CoverBin>("a2", point->getStmts());
  ASSERT_NE(selected, nullptr);
  EXPECT_EQ(getReferenced(path->getPathElems()->at(1)), selected);
}

// "User-defined cross bins and automatically generated bins may coexist in the same cross. ... This may
// be controlled using the cross_retain_auto_bins option."
TEST_F(CovergroupDeclTest, CrossHasBinsAndRetainAutoBinsOption) {
  const hldb::CoverCross *const cross = getCrossWithBins(m_design, "cg_excluded_products", "cx_variables");
  ASSERT_NE(cross, nullptr);
  const hldb::CoverageOption *const option =
      hldb::findByName<hldb::CoverageOption>("cross_retain_auto_bins", cross->getStmts());
  ASSERT_NE(option, nullptr);
  const hldb::Constant *const value = option->getValue<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), std::string_view("0"));
  EXPECT_NE(findCrossBin(cross, "of_variable"), nullptr);
}

// 19.6.1.4: "The cross bin definition uses an array literal to define the bin tuples".
// 'bins listed = '{ '{1, 2}, '{3, 4} };'
TEST_F(CovergroupDeclTest, CrossBinListsTuples) {
  const hldb::CoverBin *const bin = findCrossBin(getCrossWithBins(m_design, "cg_select", "cx_select"), "listed");
  ASSERT_NE(bin, nullptr);
  const std::vector<const hldb::Any *> tuples = getOperandsOf(bin->getValue(), vpiAssignmentPatternOp);
  ASSERT_EQ(tuples.size(), 2u);
  EXPECT_EQ(getConstants(tuples[0]), (Texts{"1", "2"}));
  EXPECT_EQ(getConstants(tuples[1]), (Texts{"3", "4"}));
}

// 19.6.2: "A group of bins can be excluded from coverage by specifying a select expression using
// ignore_bins." 'ignore_bins ignored = binsof(v_a) intersect {5, [1:3]};'
TEST_F(CovergroupDeclTest, CrossProductsAreIgnored) {
  const hldb::CoverBin *const bin =
      findCrossBin(getCrossWithBins(m_design, "cg_excluded_products", "cx_variables"), "ignored");
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getBinType(), vpiBinsTypeIgnore);
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cross_bins_mod", m_design->getAllModules());
  expectIntersect(bin->getValue(), findVariable(mod, "v_a"), {"5", "1", "3"});
}

// 19.6.3: "A group of bins can be marked as illegal by specifying a select expression using
// illegal_bins." 'illegal_bins illegal = binsof(v_b) intersect {bad};', where bad is a covergroup argument.
TEST_F(CovergroupDeclTest, CrossProductsAreIllegal) {
  const hldb::CoverCross *const cross = getCrossWithBins(m_design, "cg_excluded_products", "cx_variables");
  const hldb::CoverBin *const bin = findCrossBin(cross, "illegal");
  ASSERT_NE(bin, nullptr);
  EXPECT_EQ(bin->getBinType(), vpiBinsTypeIllegal);
  const std::vector<const hldb::Any *> select = getOperandsOf(bin->getValue(), vpiIntersectOp);
  ASSERT_EQ(select.size(), 2u);
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cross_bins_mod", m_design->getAllModules());
  ASSERT_NE(findVariable(mod, "v_b"), nullptr);
  EXPECT_EQ(getReferenced(select[0]), findVariable(mod, "v_b"));
  const std::vector<const hldb::Any *> values = getOperandsOf(select[1], vpiListOp);
  ASSERT_EQ(values.size(), 1u);
  const hldb::CoverGroup *const group = cross->getParent<hldb::CoverGroup>();
  ASSERT_NE(group, nullptr);
  const hldb::IODecl *const bad = hldb::findByName<hldb::IODecl>("bad", group->getIODecls());
  ASSERT_NE(bad, nullptr);
  EXPECT_EQ(getReferenced(values[0]), bad);
}

// --- IEEE 1800-2023 19.7, 19.7.1: coverage options -----------------------

static const hldb::CoverGroup *getOptionsGroup(const hldb::Design *design, std::string_view name) {
  return findCoverGroup(hldb::findByDefName<hldb::Module>("options_mod", design->getAllModules()), name);
}

// The options set at one level, in order, as 'name=value'.
static std::vector<std::string> getOptions(const hldb::AnyCollection *stmts) {
  std::vector<std::string> options;
  if (stmts == nullptr) return options;
  for (const hldb::Any *const stmt : *stmts) {
    const hldb::CoverageOption *const option = any_cast<hldb::CoverageOption>(stmt);
    if (option == nullptr) continue;
    const hldb::Constant *const value = option->getValue<hldb::Constant>();
    options.emplace_back(std::string(option->getName()) + "=" +
                         std::string((value == nullptr) ? std::string_view("<none>") : value->getDecompile()));
  }
  return options;
}

using Options = std::vector<std::string>;

// "All instance options can be specified at the covergroup level."
TEST_F(CovergroupDeclTest, CovergroupHasEveryInstanceOption) {
  const hldb::CoverGroup *const group = getOptionsGroup(m_design, "cg_instance_options");
  ASSERT_NE(group, nullptr);
  EXPECT_EQ(getOptions(group->getStmts()),
            (Options{"name=\"all\"", "weight=2", "goal=90", "comment=\"group\"", "at_least=3", "auto_bin_max=32",
                     "cross_num_print_missing=5", "cross_retain_auto_bins=0", "detect_overlap=1", "per_instance=1",
                     "get_inst_coverage=1"}));
}

// Table 19-2, column coverpoint. The values differ from those of the covergroup: "Individual
// coverpoints or crosses can overwrite these default values."
TEST_F(CovergroupDeclTest, CoverpointHasItsInstanceOptions) {
  const hldb::CoverGroup *const group = getOptionsGroup(m_design, "cg_instance_options");
  ASSERT_NE(group, nullptr);
  const hldb::CoverPoint *const point = findCP(group->getStmts(), "cp_options");
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(getOptions(point->getStmts()),
            (Options{"weight=4", "goal=91", "comment=\"point\"", "at_least=6", "auto_bin_max=16", "detect_overlap=0"}));
}

// Table 19-2, column cross.
TEST_F(CovergroupDeclTest, CrossHasItsInstanceOptions) {
  const hldb::CoverGroup *const group = getOptionsGroup(m_design, "cg_instance_options");
  ASSERT_NE(group, nullptr);
  const hldb::CoverCross *const cross = findCX(group->getStmts(), "cx_options");
  ASSERT_NE(cross, nullptr);
  EXPECT_EQ(getOptions(cross->getStmts()), (Options{"weight=7", "goal=92", "comment=\"cross\"", "at_least=8",
                                                    "cross_num_print_missing=9", "cross_retain_auto_bins=1"}));
}

// 19.7.1: Table 19-4, every type option at each level that allows it.
TEST_F(CovergroupDeclTest, TypeOptionsAtEveryLevel) {
  const hldb::CoverGroup *const group = getOptionsGroup(m_design, "cg_type_options");
  ASSERT_NE(group, nullptr);
  EXPECT_EQ(getOptions(group->getStmts()), (Options{"weight=2", "goal=90", "comment=\"group\"", "strobe=1",
                                                    "merge_instances=1", "distribute_first=1", "real_interval=0.5"}));
  const hldb::CoverPoint *const point = findCP(group->getStmts(), "cp_options");
  ASSERT_NE(point, nullptr);
  EXPECT_EQ(getOptions(point->getStmts()), (Options{"weight=3", "goal=91", "comment=\"point\"", "real_interval=0.25"}));
  const hldb::CoverCross *const cross = findCX(group->getStmts(), "cx_options");
  ASSERT_NE(cross, nullptr);
  EXPECT_EQ(getOptions(cross->getStmts()), (Options{"weight=4", "goal=92", "comment=\"cross\""}));
}

// 19.7: "There are two types of options: those that are specific to an instance of a covergroup and
// those that specify an option for the covergroup type as a whole."
TEST_F(CovergroupDeclTest, TypeOptionsDifferFromInstanceOptions) {
  GTEST_SKIP() << "known gap: a type option is stored as an instance option, so 'type_option.weight = 2;' cannot be "
                  "told apart from 'option.weight = 2;' (IEEE 1800-2023 19.7)";
  const hldb::CoverGroup *const instance = getOptionsGroup(m_design, "cg_instance_options");
  const hldb::CoverGroup *const type = getOptionsGroup(m_design, "cg_type_options");
  ASSERT_NE(instance, nullptr);
  ASSERT_NE(type, nullptr);
  const hldb::CoverageOption *const instanceWeight =
      hldb::findByName<hldb::CoverageOption>("weight", instance->getStmts());
  const hldb::CoverageOption *const typeWeight = hldb::findByName<hldb::CoverageOption>("weight", type->getStmts());
  ASSERT_NE(instanceWeight, nullptr);
  ASSERT_NE(typeWeight, nullptr);
  EXPECT_EQ(instanceWeight->getOptionType(), vpiCoverageOptionOption);
  EXPECT_EQ(typeWeight->getOptionType(), vpiCoverageOptionTypeOption);
}

// "Each instance of a covergroup can initialize an instance-specific option to a different value."
// 'option.comment = inst_comment;' and, in the coverpoint, 'option.weight = w;' use the formals.
TEST_F(CovergroupDeclTest, InstanceOptionsUseCovergroupFormals) {
  const hldb::CoverGroup *const group = getOptionsGroup(m_design, "cg_option_values");
  ASSERT_NE(group, nullptr);
  const hldb::CoverageOption *const comment = hldb::findByName<hldb::CoverageOption>("comment", group->getStmts());
  ASSERT_NE(comment, nullptr);
  ASSERT_NE(getReferenced(comment->getValue()), nullptr);
  EXPECT_EQ(getReferenced(comment->getValue()), hldb::findByName<hldb::IODecl>("inst_comment", group->getIODecls()));
  const hldb::CoverPoint *const point = findCP(group->getStmts(), "cp_values");
  ASSERT_NE(point, nullptr);
  EXPECT_NE(getReferenced(point->getExpr()), nullptr);
  const hldb::CoverageOption *const weight = firstOption(point);
  ASSERT_NE(weight, nullptr);
  ASSERT_NE(getReferenced(weight->getValue()), nullptr);
  EXPECT_EQ(getReferenced(weight->getValue()), hldb::findByName<hldb::IODecl>("w", group->getIODecls()));
}

// 19.7.1: type options "can only be initialized via constant expressions (see 11.2.1)."
// 'type_option.weight = SCALE;' uses a parameter.
TEST_F(CovergroupDeclTest, TypeOptionUsesConstantExpression) {
  const hldb::CoverGroup *const group = getOptionsGroup(m_design, "cg_option_values");
  ASSERT_NE(group, nullptr);
  const hldb::CoverageOption *const weight = hldb::findByName<hldb::CoverageOption>("weight", group->getStmts());
  ASSERT_NE(weight, nullptr);
  const hldb::Any *const constant = getReferenced(weight->getValue());
  ASSERT_NE(constant, nullptr);
  EXPECT_EQ(constant->getAnyType(), hldb::AnyType::Parameter);
  EXPECT_EQ(constant->getName(), std::string_view("SCALE"));
}

// --- IEEE 1800-2023 19.8.1: scope of the sample() formals ----------------

// The expression shall refer to the formal of sample(), not to the module variable of the same name.
static void expectSampleFormal(const hldb::Any *expr, const hldb::Module *mod, std::string_view name) {
  ASSERT_NE(findVariable(mod, name), nullptr) << name;
  const hldb::CoverGroup *const group = findCoverGroup(mod, "cg_sample_scope");
  ASSERT_NE(group, nullptr);
  const hldb::Function *const sample = group->getCoverageEvent<hldb::Function>();
  ASSERT_NE(sample, nullptr);
  const hldb::IODecl *const formal = hldb::findByName<hldb::IODecl>(name, sample->getIODecls());
  ASSERT_NE(formal, nullptr) << name;
  EXPECT_EQ(getReferenced(expr), formal) << name;
}

// "The formal arguments of an overridden sample method shall be searched before the enclosing scope".
// The module has variables with the same names: value, flag and enable.
TEST_F(CovergroupDeclTest, SampleFormalsHideVariablesInCoverpoint) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("sample_scope_mod", m_design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, "cg_sample_scope");
  ASSERT_NE(group, nullptr);
  const hldb::CoverPoint *const point = findCP(group->getStmts(), "cp_value");
  ASSERT_NE(point, nullptr);
  expectSampleFormal(point->getExpr(), mod, "value");
  expectSampleFormal(point->getCondition(), mod, "enable");
  ASSERT_NE(firstBin(point), nullptr);
  expectSampleFormal(firstBin(point)->getCondition(), mod, "flag");
}

// 'cx_formals : cross value, flag iff (enable);'
TEST_F(CovergroupDeclTest, SampleFormalsHideVariablesInCross) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("sample_scope_mod", m_design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, "cg_sample_scope");
  ASSERT_NE(group, nullptr);
  const hldb::CoverCross *const cross = findCX(group->getStmts(), "cx_formals");
  ASSERT_NE(cross, nullptr);
  ASSERT_NE(cross->getCrossItems(), nullptr);
  ASSERT_EQ(cross->getCrossItems()->size(), 2u);
  expectSampleFormal(cross->getCrossItems()->at(0), mod, "value");
  expectSampleFormal(cross->getCrossItems()->at(1), mod, "flag");
  expectSampleFormal(cross->getCondition(), mod, "enable");
}

// A name that is not a formal of sample() is found in the enclosing scope. 'cp_outer : coverpoint outer_only;'
TEST_F(CovergroupDeclTest, EnclosingScopeIsSearchedAfterSampleFormals) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("sample_scope_mod", m_design->getAllModules());
  const hldb::CoverGroup *const group = findCoverGroup(mod, "cg_sample_scope");
  ASSERT_NE(group, nullptr);
  const hldb::CoverPoint *const point = findCP(group->getStmts(), "cp_outer");
  ASSERT_NE(point, nullptr);
  ASSERT_NE(findVariable(mod, "outer_only"), nullptr);
  EXPECT_EQ(getReferenced(point->getExpr()), findVariable(mod, "outer_only"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
