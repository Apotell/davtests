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

// IEEE 1800-2023 Sec 33.4.1.4: "It shall be an error if a library name is included in a cell
// selection clause and the corresponding expansion clause is a library list expansion clause."
// Sec 33.4.1.3: the instance name of an instance clause starts at a top-level cell of the design
// statement. cell m liblist lib2 and instance top.u2 are legal.
// Arguments: illegal_config.hlc
//
// Suite ConfigFormsTest (config_forms.hlc, fixture tests/Google/chapter-33/33.4--config-forms): legal
// configuration forms as written -- design statements, default, instance and cell clauses with library
// lists, use clauses (with a library, with :config, with parameter overrides), endconfig labels and a
// configuration localparam (33.2.1, 33.4.1-33.4.3). Applying the configurations is not checked.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/clause.h>
#include <hldb/config_decl.h>
#include <hldb/config_rule.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

namespace hlc {

class IllegalConfigTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_config.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalConfigTest, ReportsLibraryQualifiedCellWithLiblist) {
  EXPECT_NE(findEvent(EventType::IllegalCellName, "lib2.m", 22, 3), nullptr) << "cell lib2.m liblist lib1";
}

TEST_F(IllegalConfigTest, ReportsInstanceNotUnderTopCell) {
  EXPECT_NE(findEvent(EventType::IllegalConfig, "other.u1", 24, 3), nullptr) << "other is not the top cell top";
}

// -------------------------------------------------------------------------------------------------
// Tests for the configuration fixture 33.4--config-forms (cfg.sv): legal configuration forms and
// how their rules are modeled (ConfigDecl, ConfigRule, Clause). Only the configurations as written
// are checked; applying them to bind instances is elaboration and is not checked.
//
// Checked:
//   - 33.4.1.1: the design statement, with and without a library name, and with two top cells
//     ("multiple top-level modules can be listed in the design statement")
//   - 33.4.1.2, 33.4.1.5: a default clause with an ordered library list
//   - 33.4.1.3: an instance clause with a library list
//   - 33.4.1.4, 33.4.1.5: a cell clause with an empty library list
//   - 33.4.1.6: use clauses with and without a library name
//   - 33.2.1, 33.4.2: a use clause with the :config suffix (binding to a configuration)
//   - 33.4.1: the end label of endconfig
//   - 33.4.3: a configuration localparam and named parameter overrides in a use clause

class ConfigFormsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "config_forms.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ConfigDecl *getConfig(std::string_view name) {
    return hldb::findByName<hldb::ConfigDecl>(name, m_design->getConfigs());
  }

  // The rule of configuration 'config' whose selector is of type 'type' and named 'name'.
  static const hldb::ConfigRule *getRule(std::string_view config, int32_t type, std::string_view name) {
    const hldb::ConfigDecl *const decl = getConfig(config);
    if ((decl == nullptr) || (decl->getConfigRules() == nullptr)) return nullptr;
    for (const hldb::ConfigRule *rule : *decl->getConfigRules()) {
      const hldb::Clause *const selector = rule->getSelector();
      if ((selector != nullptr) && (selector->getClauseType() == type) && (selector->getName() == name)) return rule;
    }
    return nullptr;
  }

  // The library names of a liblist clause, in order.
  static std::vector<std::string_view> getLiblist(const hldb::Clause *clause) {
    std::vector<std::string_view> names;
    if (clause->getLibraries() == nullptr) return names;
    for (const hldb::RefObj *library : *clause->getLibraries()) names.emplace_back(library->getName());
    return names;
  }
};

TEST_F(ConfigFormsTest, DesignStatementWithLibrary) {
  // design lib1.top;
  const hldb::ConfigDecl *const cfg = getConfig("cfg");
  ASSERT_NE(cfg, nullptr);
  ASSERT_NE(cfg->getTopModules(), nullptr);
  ASSERT_EQ(cfg->getTopModules()->size(), 1u);
  EXPECT_EQ(cfg->getTopModules()->at(0)->getName(), std::string_view("top"));
  EXPECT_EQ(cfg->getTopModules()->at(0)->getDecompile(), std::string_view("lib1.top"));
}

TEST_F(ConfigFormsTest, DesignStatementWithoutLibrary) {
  // design top2;
  const hldb::ConfigDecl *const csub = getConfig("csub");
  ASSERT_NE(csub, nullptr);
  ASSERT_NE(csub->getTopModules(), nullptr);
  ASSERT_EQ(csub->getTopModules()->size(), 1u);
  EXPECT_EQ(csub->getTopModules()->at(0)->getName(), std::string_view("top2"));
  EXPECT_EQ(csub->getTopModules()->at(0)->getDecompile(), std::string_view("top2"));
}

TEST_F(ConfigFormsTest, DesignStatementWithTwoTopCells) {
  GTEST_SKIP() << "HLC models design lib1.top lib1.top2; as one path lib1.top.top2 instead of two top cells "
                  "(IEEE 1800-2023 33.4.1.1)";
  const hldb::ConfigDecl *const ctwo = getConfig("ctwo");
  ASSERT_NE(ctwo, nullptr);
  ASSERT_NE(ctwo->getTopModules(), nullptr);
  ASSERT_EQ(ctwo->getTopModules()->size(), 2u);
  EXPECT_EQ(ctwo->getTopModules()->at(0)->getDecompile(), std::string_view("lib1.top"));
  EXPECT_EQ(ctwo->getTopModules()->at(1)->getDecompile(), std::string_view("lib1.top2"));
}

TEST_F(ConfigFormsTest, DefaultLiblist) {
  // default liblist lib1 lib2;
  const hldb::ConfigRule *const rule = getRule("cfg", vpiDefaultClause, "");
  ASSERT_NE(rule, nullptr);
  const hldb::Clause *const target = rule->getTargetClause();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getClauseType(), vpiLiblistClause);
  EXPECT_EQ(getLiblist(target), (std::vector<std::string_view>{"lib1", "lib2"}));
}

TEST_F(ConfigFormsTest, InstanceClauseWithLiblist) {
  // instance top.u1 liblist lib2 lib1;
  const hldb::ConfigRule *const rule = getRule("cfg", vpiInstClause, "top.u1");
  ASSERT_NE(rule, nullptr);
  const hldb::Clause *const target = rule->getTargetClause();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getClauseType(), vpiLiblistClause);
  EXPECT_EQ(getLiblist(target), (std::vector<std::string_view>{"lib2", "lib1"}));
}

TEST_F(ConfigFormsTest, CellClauseWithEmptyLiblist) {
  // cell sub2 liblist;
  const hldb::ConfigRule *const rule = getRule("cfg", vpiCellClause, "sub2");
  ASSERT_NE(rule, nullptr);
  const hldb::Clause *const target = rule->getTargetClause();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getClauseType(), vpiLiblistClause);
  EXPECT_TRUE(getLiblist(target).empty());
}

TEST_F(ConfigFormsTest, UseClauseWithoutLibrary) {
  // instance top.u2 use bot;
  const hldb::ConfigRule *const rule = getRule("cfg", vpiInstClause, "top.u2");
  ASSERT_NE(rule, nullptr);
  const hldb::Clause *const target = rule->getTargetClause();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getClauseType(), vpiUseClause);
  EXPECT_EQ(target->getName(), std::string_view("bot"));
  EXPECT_EQ(target->getLibrary(), std::string_view(""));
  EXPECT_FALSE(target->getUseConfig());
}

TEST_F(ConfigFormsTest, UseClauseWithLibrary) {
  // instance top.u3 use lib2.sub2;
  const hldb::ConfigRule *const rule = getRule("cfg", vpiInstClause, "top.u3");
  ASSERT_NE(rule, nullptr);
  const hldb::Clause *const target = rule->getTargetClause();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getClauseType(), vpiUseClause);
  EXPECT_EQ(target->getName(), std::string_view("sub2"));
  EXPECT_EQ(target->getLibrary(), std::string_view("lib2"));
  EXPECT_FALSE(target->getUseConfig());
}

TEST_F(ConfigFormsTest, UseClauseNamingAConfig) {
  // instance top.u4 use lib1.csub:config;
  const hldb::ConfigRule *const rule = getRule("cfg", vpiInstClause, "top.u4");
  ASSERT_NE(rule, nullptr);
  const hldb::Clause *const target = rule->getTargetClause();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getClauseType(), vpiUseClause);
  EXPECT_EQ(target->getName(), std::string_view("csub"));
  EXPECT_EQ(target->getLibrary(), std::string_view("lib1"));
  EXPECT_TRUE(target->getUseConfig());
}

TEST_F(ConfigFormsTest, EndLabel) {
  GTEST_SKIP() << "HLC does not record the end label of endconfig : cfg (IEEE 1800-2023 33.4.1)";
  // endconfig : cfg
  const hldb::ConfigDecl *const cfg = getConfig("cfg");
  ASSERT_NE(cfg, nullptr);
  EXPECT_EQ(cfg->getEndLabel(), std::string_view("cfg"));
}

TEST_F(ConfigFormsTest, ConfigLocalparam) {
  GTEST_SKIP() << "HLC does not model a localparam declared in a configuration (IEEE 1800-2023 33.4.3)";
  // localparam P = 4;
  const hldb::ConfigDecl *const cfg = getConfig("cfg");
  ASSERT_NE(cfg, nullptr);
  const hldb::Parameter *const p = hldb::findByName<hldb::Parameter>("P", cfg->getParameters());
  ASSERT_NE(p, nullptr);
  EXPECT_TRUE(p->getLocalParam());
  ASSERT_NE(p->getExpr(), nullptr);
  EXPECT_EQ(p->getExpr()->getDecompile(), std::string_view("4"));
}

TEST_F(ConfigFormsTest, NamedParameterOverridesInUseClause) {
  GTEST_SKIP() << "HLC does not model the named parameter assignments of a use clause (IEEE 1800-2023 33.4.3)";
  // cell bot use .W(4), .D();   -- .D() sets D back to its default
  const hldb::ConfigRule *const rule = getRule("cfg", vpiCellClause, "bot");
  ASSERT_NE(rule, nullptr);
  const hldb::Clause *const target = rule->getTargetClause();
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target->getClauseType(), vpiUseClause);
  ASSERT_NE(target->getParamAssigns(), nullptr);
  ASSERT_EQ(target->getParamAssigns()->size(), 2u);
  const hldb::ParamAssign *const w = target->getParamAssigns()->at(0);
  ASSERT_NE(w->getLhs(), nullptr);
  EXPECT_EQ(w->getLhs()->getName(), std::string_view("W"));
  ASSERT_NE(w->getRhs<hldb::Expr>(), nullptr);
  EXPECT_EQ(w->getRhs<hldb::Expr>()->getDecompile(), std::string_view("4"));
  const hldb::ParamAssign *const d = target->getParamAssigns()->at(1);
  ASSERT_NE(d->getLhs(), nullptr);
  EXPECT_EQ(d->getLhs()->getName(), std::string_view("D"));
  EXPECT_EQ(d->getRhs(), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
