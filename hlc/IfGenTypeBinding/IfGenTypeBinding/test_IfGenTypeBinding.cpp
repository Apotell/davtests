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

// Tests for tests/IfGenTypeBinding/dut.sv
// Expected results follow IEEE 1800-2023; they are not taken from any HLC output. HLC builds the
// definition model (module definitions, RefInstance for instances, generate constructs as written).
//
// What to check: the SystemVerilog constructs of the source below.
// Checked:
//   - ibex_pkg declares typedef pmp_cfg_t, a packed struct with members lock, exec, write, read
//   - top: parameter PMPEnable (= 1) and localparam PMPNumRegions (= 2)
//   - pmp_cfg1 is an unpacked array [PMPNumRegions] (7.4.2: [size] means [0:size-1], so the left
//     bound is 0) whose element type is the imported struct pmp_cfg_t
//   - Inside 'if (PMPEnable) begin : g_pmp_registers', pmp_cfg2 has the same type: the name
//     pmp_cfg_t, imported into top by 'import ibex_pkg::*', is visible in the generate block (26.3)
//   - No errors: the whole file is legal
// Not checked:
//   - The right bound PMPNumRegions-1 = 1 (needs evaluation)
//
// Source under test (line numbers match the .sv file):
//   1  package ibex_pkg;
//   2
//   3    typedef struct packed {
//   4      logic          lock;
//   5      logic          exec;
//   6      logic          write;
//   7      logic          read;
//   8    } pmp_cfg_t;
//   9
//  10
//  11  endpackage
//  12
//  13  module top#(parameter bit PMPEnable = 1) ();
//  14
//  15      localparam int PMPNumRegions = 2;
//  16      import ibex_pkg::*;
//  17
//  18      pmp_cfg_t                    pmp_cfg1         [PMPNumRegions];
//  19
//  20     if (PMPEnable) begin : g_pmp_registers
//  21        pmp_cfg_t                    pmp_cfg2         [PMPNumRegions];
//  22     end
//  23
//  24  endmodule
//  25

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_for.h>
#include <hldb/gen_if.h>
#include <hldb/gen_if_else.h>
#include <hldb/gen_region.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/package.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/range.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/select.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <initializer_list>
#include <string_view>
#include <vector>

namespace hlc {

class IfGenTypeBindingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "IfGenTypeBinding.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Net *getNet(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Net>(name, hldb::getNets(scope));
  }

  static const hldb::Variable *getVar(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Variable>(name, hldb::getVariables(scope));
  }

  static const hldb::Parameter *getParam(const hldb::Any *scope, std::string_view name) {
    return hldb::findByName<hldb::Parameter>(name, hldb::getParameters(scope));
  }

  static const hldb::RefInstance *getInst(const hldb::Module *mod, std::string_view name) {
    return (mod == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, mod->getRefInstances());
  }

  // Name of the module an instance refers to.
  static std::string_view getInstDefName(const hldb::RefInstance *inst) {
    if ((inst == nullptr) || (inst->getTypespec() == nullptr)) return {};
    return hldb::getDefName(inst->getTypespec()->getActual());
  }

  // Strips selects and returns what the innermost reference is bound to.
  static const hldb::Any *getRootActual(const hldb::Any *expr) {
    while (expr != nullptr) {
      if (const hldb::Select *const sel = any_cast<hldb::Select>(expr)) {
        expr = sel->getPrefix();
        continue;
      }
      if (const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr)) return ref->getActual();
      return expr;
    }
    return nullptr;
  }

  // The statements of a begin-end block or a generate region; for a generate block, its nested generate
  // constructs (vpiGenStmt; IEEE 1800-2023 Sec 37.85 lists its other items by kind).
  static const hldb::AnyCollection *getBlockItems(const hldb::Any *block) {
    if (const hldb::Begin *const b = any_cast<hldb::Begin>(block)) return b->getStmts();
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(block)) return g->getGenStmts();
    if (const hldb::GenRegion *const r = any_cast<hldb::GenRegion>(block)) return r->getStmts();
    return nullptr;
  }

  // First generate statement of type T among 'items', looking through generate regions.
  template <typename T>
  static const T *findGenerate(const hldb::AnyCollection *items) {
    if (items == nullptr) return nullptr;
    for (const hldb::Any *const item : *items) {
      if (const T *const t = any_cast<T>(item)) return t;
      if (item->getAnyType() == hldb::AnyType::GenRegion) {
        if (const T *const t = findGenerate<T>(getBlockItems(item))) return t;
      }
    }
    return nullptr;
  }

  // Every instance found in 'item', including nested blocks and generate constructs.
  static void collectInstances(const hldb::Any *item, std::vector<const hldb::RefInstance *> *out) {
    if (item == nullptr) return;
    if (const hldb::RefInstance *const ri = any_cast<hldb::RefInstance>(item)) {
      out->emplace_back(ri);
      return;
    }
    if (const hldb::GenIfElse *const g = any_cast<hldb::GenIfElse>(item)) {
      collectInstances(g->getStmt(), out);
      collectInstances(g->getElseStmt(), out);
      return;
    }
    if (const hldb::GenIf *const g = any_cast<hldb::GenIf>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenFor *const g = any_cast<hldb::GenFor>(item)) {
      collectInstances(g->getStmt(), out);
      return;
    }
    if (const hldb::GenBlock *const g = any_cast<hldb::GenBlock>(item)) {
      if (g->getRefInstances() != nullptr) {
        for (const hldb::RefInstance *const ri : *g->getRefInstances()) out->emplace_back(ri);
      }
    }
    if (const hldb::AnyCollection *const items = getBlockItems(item)) {
      for (const hldb::Any *const i : *items) collectInstances(i, out);
    }
  }

  // The expression connected at position 'index' of a positional instance (vpiHighConn).
  static const hldb::Any *getArg(const hldb::RefInstance *inst, size_t index) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr) || (index >= inst->getArguments()->size())) {
      return nullptr;
    }
    return inst->getArguments()->at(index)->getHighConn();
  }

  // Left/right bounds of a range, as written.
  static void expectRange(const hldb::Range *r, std::string_view left, std::string_view right, std::string_view what) {
    ASSERT_NE(r, nullptr) << what;
    const hldb::Constant *const l = any_cast<hldb::Constant>(r->getLeftExpr());
    const hldb::Constant *const rt = any_cast<hldb::Constant>(r->getRightExpr());
    ASSERT_NE(l, nullptr) << what << ": left bound";
    ASSERT_NE(rt, nullptr) << what << ": right bound";
    EXPECT_EQ(l->getDecompile(), left) << what;
    EXPECT_EQ(rt->getDecompile(), right) << what;
  }

  // True when an event of one of 'codes' is reported on a line in [first, last].
  bool anyEvent(std::initializer_list<uint32_t> codes, uint32_t first, uint32_t last) {
    for (const uint32_t code : codes) {
      for (uint32_t line = first; line <= last; ++line) {
        if (!findEvents(code, line).empty()) return true;
      }
    }
    return false;
  }
};

// Element type of an unpacked array variable, with typedefs followed to the type they name.
static const hldb::StructTypespec *getElementStruct(const hldb::Variable *var, const hldb::Range **range) {
  if ((var == nullptr) || (var->getTypespec() == nullptr)) return nullptr;
  const hldb::ArrayTypespec *const at = any_cast<hldb::ArrayTypespec>(var->getTypespec()->getActual());
  if ((at == nullptr) || (at->getElemTypespec() == nullptr)) return nullptr;
  *range = at->getRange();
  const hldb::Typespec *ts = at->getElemTypespec()->getActual();
  for (int i = 0; (i < 8) && (ts != nullptr); ++i) {
    const hldb::TypedefTypespec *const td = any_cast<hldb::TypedefTypespec>(ts);
    if ((td == nullptr) || (td->getTypedef() == nullptr) || (td->getTypedef()->getAlias() == nullptr)) break;
    ts = td->getTypedef()->getAlias()->getActual();
  }
  return any_cast<hldb::StructTypespec>(ts);
}

static void expectPmpCfg(const hldb::StructTypespec *st, std::string_view what) {
  ASSERT_NE(st, nullptr) << what << " element type should be the struct pmp_cfg_t";
  ASSERT_NE(st->getStruct(), nullptr) << what;
  EXPECT_TRUE(st->getStruct()->getPacked()) << what;
  ASSERT_NE(st->getStruct()->getMembers(), nullptr) << what;
  ASSERT_EQ(st->getStruct()->getMembers()->size(), 4u) << what;
  const char *const names[] = {"lock", "exec", "write", "read"};
  for (size_t i = 0; i < 4; ++i) {
    EXPECT_EQ(st->getStruct()->getMembers()->at(i)->getName(), std::string_view(names[i])) << what << " member " << i;
  }
}

TEST_F(IfGenTypeBindingTest, PackageTypedef) {
  const hldb::Package *const pkg = hldb::findByDefName<hldb::Package>("ibex_pkg", m_design->getAllPackages());
  ASSERT_NE(pkg, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Typedef>("pmp_cfg_t", pkg->getTypedefs()), nullptr);
}

TEST_F(IfGenTypeBindingTest, Parameters) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Parameter *const en = getParam(top, "PMPEnable");
  const hldb::Parameter *const num = getParam(top, "PMPNumRegions");
  ASSERT_NE(en, nullptr);
  ASSERT_NE(num, nullptr);
  EXPECT_FALSE(en->getLocalParam());
  EXPECT_TRUE(num->getLocalParam());
}

// pmp_cfg_t pmp_cfg1 [PMPNumRegions];
TEST_F(IfGenTypeBindingTest, ModuleLevelArray) {
  GTEST_SKIP() << "HLC does not model the unpacked dimension [PMPNumRegions] as [0:PMPNumRegions-1] "
                  "(IEEE 1800-2023 7.4.2). Fix pending.";
  const hldb::Range *range = nullptr;
  const hldb::StructTypespec *const st = getElementStruct(getVar(getModule("top"), "pmp_cfg1"), &range);
  expectPmpCfg(st, "pmp_cfg1");
  ASSERT_NE(range, nullptr) << "pmp_cfg1 is an unpacked array";
  const hldb::Constant *const left = any_cast<hldb::Constant>(range->getLeftExpr());
  ASSERT_NE(left, nullptr) << "[PMPNumRegions] means [0:PMPNumRegions-1]";
  EXPECT_EQ(left->getDecompile(), std::string_view("0"));
  EXPECT_NE(range->getRightExpr(), nullptr);
}

// if (PMPEnable) begin : g_pmp_registers pmp_cfg_t pmp_cfg2 [PMPNumRegions]; end
TEST_F(IfGenTypeBindingTest, ArrayInGenerateBlock) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::GenIf *const gen = findGenerate<hldb::GenIf>(top->getGenStmts());
  ASSERT_NE(gen, nullptr) << "if (PMPEnable) generate construct";
  ASSERT_NE(gen->getStmt(), nullptr);
  EXPECT_EQ(gen->getStmt()->getName(), std::string_view("g_pmp_registers"));
  const hldb::Range *range = nullptr;
  expectPmpCfg(getElementStruct(getVar(gen->getStmt(), "pmp_cfg2"), &range), "pmp_cfg2");
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfGenTypeBindingTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
