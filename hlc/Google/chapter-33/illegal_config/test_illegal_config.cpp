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

// Suite ConfigRulesIllegalTest (config_rules_illegal.hlc, fixture
// tests/Google/chapter-33/33.4--config-rules-illegal): configurations that break a rule of 33.4.1-33.4.3
// -- design statements, default clauses, instance clauses into another configuration, and illegal
// configuration localparams and use clause parameter overrides.
//
// IEEE 1800-2023 Sec 33.4.1.4: "It shall be an error if a library name is included in a cell
// selection clause and the corresponding expansion clause is a library list expansion clause."
// Sec 33.4.1.3: the instance name of an instance clause starts at a top-level cell of the design
// statement. cell m liblist lib2 and instance top.u2 are legal.
// Arguments: illegal_config.hlc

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

// -------------------------------------------------------------------------------------------------
// Tests for the configuration fixture 33.4--config-rules-illegal: configurations that break a
// rule of IEEE 1800-2023 Sec 33.4. Every rule is decidable from the configuration, the library map
// and the module source; none needs the configuration to be applied.
//
// Checked:
//   - 33.4.1.1, 33.4.1.2: a second design statement, a rule before the design statement and a
//     default use clause are syntax errors (the grammar of Syntax 33-4 does not allow them)
//   - 33.4.1.1: a design statement that names a configuration
//   - 33.4.1.2: two default clauses with a library list
//   - 33.4.2: an instance clause into the hierarchy of another configuration
//   - 33.4.3: a configuration localparam that is not a literal, a positional parameter override, a
//     hierarchical identifier that is not the only term, a call of a user function
//
// HLC does not report the rules of cfg.sv yet: those tests are skipped with the reason, and assert
// the error the standard requires at the offending item.

class ConfigRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "config_rules_illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ConfigRulesIllegalTest, SecondDesignStatement) {
  // two_design.sv: design lib1.top; design lib1.bot;
  EXPECT_NE(findEvent(EventType::ParseError, 47, 2), nullptr) << "at the second 'design'";
}

TEST_F(ConfigRulesIllegalTest, RuleBeforeDesignStatement) {
  // rule_before_design.sv: default liblist lib1; design lib1.top;
  EXPECT_NE(findEvent(EventType::ParseError, 48, 2), nullptr) << "at 'default'";
}

TEST_F(ConfigRulesIllegalTest, DefaultWithUseClause) {
  // default_use.sv: default use lib1.bot;
  EXPECT_NE(findEvent(EventType::ParseError, 52, 10), nullptr) << "at 'use'";
}

TEST_F(ConfigRulesIllegalTest, TwoDefaultLiblistClauses) {
  GTEST_SKIP() << "HLC accepts two default liblist clauses in one configuration (IEEE 1800-2023 33.4.1.2)";
  // 33.4.1.2: "For other expansion clauses, there cannot be more than one default clause that
  // specifies the expansion clause." -- the second default liblist lib1;
  EXPECT_NE(findEvent(EventType::IllegalConfig, 22, 3), nullptr);
}

TEST_F(ConfigRulesIllegalTest, DesignStatementNamesAConfig) {
  GTEST_SKIP() << "HLC accepts a design statement whose cell is a configuration (IEEE 1800-2023 33.4.1.1)";
  // 33.4.1.1: "The cell or cells identified cannot be configurations themselves." --
  // design lib1.c_twodef; where c_twodef is the configuration above, in lib1.
  EXPECT_NE(findEvent(EventType::IllegalConfig, 26, 10), nullptr);
}

TEST_F(ConfigRulesIllegalTest, LocalparamNotALiteral) {
  GTEST_SKIP() << "HLC accepts a configuration localparam set to an expression (IEEE 1800-2023 33.4.3)";
  // 33.4.3: "A localparam declared in a configuration shall be assigned a value and shall only be
  // set to a literal value." -- localparam Q = P + 1;
  EXPECT_NE(findEvent(EventType::IllegalConfigParam, 31, 14), nullptr);
}

TEST_F(ConfigRulesIllegalTest, PositionalParameterOverride) {
  GTEST_SKIP() << "HLC accepts a positional parameter override in a use clause (IEEE 1800-2023 33.4.3)";
  // 33.4.3: "Configurations may not use positional parameter notation to override parameters." --
  // instance top.u1 use #(4);
  EXPECT_NE(findEvent(EventType::IllegalConfigParam, 33, 23), nullptr);
}

TEST_F(ConfigRulesIllegalTest, HierarchicalIdentifierNotTheOnlyTerm) {
  GTEST_SKIP() << "HLC accepts a hierarchical identifier with another term in a configuration parameter "
                  "override (IEEE 1800-2023 33.4.3)";
  // 33.4.3: "If a hierarchical identifier is used, it shall be the only term in the expression,
  // e.g., a.b.c + 7 is invalid." -- instance top.u2 use .W(top.WIDTH + 7);
  EXPECT_NE(findEvent(EventType::IllegalConfigParam, 34, 26), nullptr);
}

TEST_F(ConfigRulesIllegalTest, UserFunctionInParameterOverride) {
  GTEST_SKIP() << "HLC accepts a user function call in a configuration parameter override (IEEE 1800-2023 "
                  "33.4.3)";
  // 33.4.3: "A parameter override in a configuration shall not refer to a constant function other
  // than a built-in constant system function." -- instance top.u3 use .W(f(2));
  EXPECT_NE(findEvent(EventType::IllegalConfigParam, 35, 26), nullptr);
}

TEST_F(ConfigRulesIllegalTest, InstanceClauseIntoAnotherConfig) {
  GTEST_SKIP() << "HLC accepts an instance clause below an instance bound to another configuration (IEEE "
                  "1800-2023 33.4.2)";
  // 33.4.2: "It shall be an error for an instance clause to specify a hierarchical path to an
  // instance that occurs within a hierarchy specified by another config." --
  // instance top.u4 use lib1.c_bot:config; instance top.u4.b1 liblist lib1;
  EXPECT_NE(findEvent(EventType::IllegalConfig, 47, 3), nullptr);
}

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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
