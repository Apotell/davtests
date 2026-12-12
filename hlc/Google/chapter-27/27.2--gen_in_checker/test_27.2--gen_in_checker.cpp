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

// IEEE 1800-2023 Syntax 27-1, footnote 35: "Within a checker_declaration, it shall only be legal
// for a generate_item to be a checker_or_generate_item." Checker chk holds an if-generate on
// package parameter cfg::STRICT whose block s holds concurrent assertion a1 and whose else block
// l holds cover c1. Module m instantiates the checker.
// Source: tests/Google/chapter-27/27.2--gen_in_checker.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/checker_decl.h>
#include <hldb/constant.h>
#include <hldb/cover.h>
#include <hldb/design.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if_else.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/package.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/select.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace hlc {

class GenInCheckerTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "27.2--gen_in_checker.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // What the reference at the root of a (possibly nested) select is bound to.
  static const hldb::Any *rootActual(const hldb::Any *expr) {
    while ((expr != nullptr) && (expr->getAnyType() != hldb::AnyType::RefObj)) {
      const hldb::Select *const sel = any_cast<hldb::Select>(expr);
      if (sel == nullptr) return nullptr;
      expr = sel->getPrefix();
    }
    return (expr == nullptr) ? nullptr : static_cast<const hldb::RefObj *>(expr)->getActual();
  }

  // Parameter 'name' in 'params' with constant default 'value' and the given local-ness.
  template <typename C>
  static void expectParam(const C *params, std::string_view name, std::string_view value, bool local) {
    const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>(name, params);
    ASSERT_NE(p, nullptr) << name;
    EXPECT_EQ(p->getLocalParam(), local) << name;
    const hldb::Constant *const c = p->getExpr<hldb::Constant>();
    ASSERT_NE(c, nullptr) << name;
    EXPECT_EQ(c->getDecompile(), value) << name;
  }

  // Ports of module 'name', in order, with their directions.
  static void expectPorts(std::string_view name, const std::vector<std::pair<std::string_view, int32_t>> &ports) {
    const hldb::Module *const m = getModule(name);
    ASSERT_NE(m, nullptr) << name;
    ASSERT_NE(m->getPorts(), nullptr) << name;
    ASSERT_EQ(m->getPorts()->size(), ports.size()) << name;
    for (size_t k = 0; k < ports.size(); ++k) {
      const hldb::Port *const p = m->getPorts()->at(k);
      EXPECT_EQ(p->getName(), ports[k].first) << name << " port " << k;
      EXPECT_EQ(p->getDirection(), ports[k].second) << name << " port " << ports[k].first;
    }
  }

  // What the expression connected to port 'index' of an instance is bound to.
  static const hldb::Any *argActual(const hldb::RefInstance *inst, size_t index) {
    if ((inst == nullptr) || (inst->getArguments() == nullptr) || (index >= inst->getArguments()->size())) {
      return nullptr;
    }
    const hldb::NamedArgument *const arg = inst->getArguments()->at(index);
    return rootActual(arg->getHighConn());
  }

  static const hldb::CheckerDecl *getChecker() {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const u : *m_design->getUnits()) {
      if (const hldb::CheckerDecl *const c = hldb::findByName<hldb::CheckerDecl>("chk", u->getCheckerDecls())) return c;
    }
    return nullptr;
  }
};

TEST_F(GenInCheckerTest, PackageParameter) {
  const hldb::Package *const cfg = hldb::findByName<hldb::Package>("cfg", m_design->getAllPackages());
  ASSERT_NE(cfg, nullptr) << "package cfg ... endpackage";
  EXPECT_EQ(cfg->getStartLine(), 23u) << "package cfg ... endpackage";
  EXPECT_EQ(cfg->getEndLine(), 25u) << "package cfg ... endpackage";

  expectParam(cfg->getParameters(), "STRICT", "1", true);
}

TEST_F(GenInCheckerTest, CheckerHeader) {
  const hldb::CheckerDecl *const chk = getChecker();
  ASSERT_NE(chk, nullptr) << "checker chk ... endchecker";
  EXPECT_EQ(chk->getStartLine(), 27u) << "checker chk ... endchecker";
  EXPECT_EQ(chk->getEndLine(), 34u) << "checker chk ... endchecker";

  ASSERT_NE(chk->getPorts(), nullptr);
  ASSERT_EQ(chk->getPorts()->size(), 2u) << "(logic a, logic clk)";
  EXPECT_EQ(chk->getPorts()->at(0)->getName(), std::string_view("a"));
  EXPECT_EQ(chk->getPorts()->at(1)->getName(), std::string_view("clk"));
}

TEST_F(GenInCheckerTest, IfGenerateOnPackageParameter) {
  const hldb::CheckerDecl *const chk = getChecker();
  ASSERT_NE(chk, nullptr);
  ASSERT_NE(chk->getGenStmts(), nullptr);
  ASSERT_EQ(chk->getGenStmts()->size(), 1u);
  const hldb::GenIfElse *const gie = any_cast<hldb::GenIfElse>(chk->getGenStmts()->at(0));
  ASSERT_NE(gie, nullptr);
  const hldb::Package *const cfg = hldb::findByName<hldb::Package>("cfg", m_design->getAllPackages());
  ASSERT_NE(cfg, nullptr);
  EXPECT_EQ(rootActual(gie->getCondition()), hldb::findByName<hldb::Parameter>("STRICT", cfg->getParameters()));
  const hldb::GenBlock *const sblk = gie->getStmt<hldb::GenBlock>();
  ASSERT_NE(sblk, nullptr) << "s";
  EXPECT_EQ((sblk)->getName(), std::string_view("s"));
  ASSERT_NE(sblk, nullptr) << "begin : s ... end";
  EXPECT_EQ(sblk->getStartLine(), 28u) << "begin : s ... end";
  EXPECT_EQ(sblk->getEndLine(), 30u) << "begin : s ... end";

  ASSERT_NE(sblk->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(sblk->getConcurrentAssertions()->size(), 1u);
  const hldb::Assert *const a1 = any_cast<hldb::Assert>(sblk->getConcurrentAssertions()->at(0));
  ASSERT_NE(a1, nullptr) << "a1: assert property";
  EXPECT_EQ(a1->getStartLine(), 29u);
  const hldb::GenBlock *const lblk = gie->getElseStmt<hldb::GenBlock>();
  ASSERT_NE(lblk, nullptr) << "l";
  EXPECT_EQ((lblk)->getName(), std::string_view("l"));
  ASSERT_NE(lblk, nullptr) << "begin : l ... end";
  EXPECT_EQ(lblk->getStartLine(), 31u) << "begin : l ... end";
  EXPECT_EQ(lblk->getEndLine(), 33u) << "begin : l ... end";

  ASSERT_NE(lblk->getConcurrentAssertions(), nullptr);
  ASSERT_EQ(lblk->getConcurrentAssertions()->size(), 1u);
  const hldb::Cover *const c1 = any_cast<hldb::Cover>(lblk->getConcurrentAssertions()->at(0));
  ASSERT_NE(c1, nullptr) << "c1: cover property";
  EXPECT_EQ(c1->getStartLine(), 32u);
}

TEST_F(GenInCheckerTest, ModuleInstantiatesChecker) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  ASSERT_NE(m, nullptr) << "module m ... endmodule";
  EXPECT_EQ(m->getStartLine(), 36u) << "module m ... endmodule";
  EXPECT_EQ(m->getEndLine(), 38u) << "module m ... endmodule";

  expectPorts("m", {{"clk", vpiInput}, {"a", vpiInput}});
  const hldb::RefInstance *const u = hldb::findByName<hldb::RefInstance>("u", m->getRefInstances());
  ASSERT_NE(u, nullptr) << "chk u (a, clk);";
  EXPECT_EQ(u->getStartLine(), 37u);
  ASSERT_NE(u->getArguments(), nullptr);
  ASSERT_EQ(u->getArguments()->size(), 2u);
  EXPECT_EQ(argActual(u, 0), hldb::findByName<hldb::Net>("a", m->getNets()));
  EXPECT_EQ(argActual(u, 1), hldb::findByName<hldb::Net>("clk", m->getNets()));
}

TEST_F(GenInCheckerTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
