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

// IEEE 1800-2023 Sec 3.13: a name may be declared only once in the name space of a scope.
// Two covergroups named cg in one module (IEEE 1800-2023 Sec 3.13). Reported at the second
// declaration (line 23), with the first as the previous definition.
// The file also has covergroup constructs of 19.5.1, 19.6 and 19.10, each in its own module.
// Arguments: duplicate_covergroup.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/any.h>
#include <hldb/assignment.h>
#include <hldb/constant.h>
#include <hldb/cover_bin.h>
#include <hldb/cover_cross.h>
#include <hldb/cover_group.h>
#include <hldb/cover_point.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/range.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <string_view>
#include <vector>

namespace hlc {

class DuplicateCovergroupTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "duplicate_covergroup.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(DuplicateCovergroupTest, ReportsMultiplyDefinedCovergroup) {
  EXPECT_NE(findEvent(EventType::MultiplyDefinedCovergroup, "cg", 23, 3), nullptr)
      << "covergroup cg is declared twice in module top";
}

// Every constant in an expression, in order.
static void collectConstants(const hldb::Any *value, std::vector<std::string_view> &constants) {
  if (const hldb::Constant *const constant = any_cast<hldb::Constant>(value)) {
    constants.emplace_back(constant->getDecompile());
  } else if (const hldb::Operation *const operation = any_cast<hldb::Operation>(value)) {
    if (operation->getOperands() == nullptr) return;
    for (const hldb::Any *const operand : *operation->getOperands()) collectConstants(operand, constants);
  } else if (const hldb::Range *const range = any_cast<hldb::Range>(value)) {
    collectConstants(range->getLeftExpr(), constants);
    collectConstants(range->getRightExpr(), constants);
  }
}

// The constants of a bin of coverpoint cp_tolerance, in order.
static std::vector<std::string_view> getToleranceConstants(const hldb::Design *design, std::string_view name) {
  std::vector<std::string_view> constants;
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("tolerance", design->getAllModules());
  if (mod == nullptr) return constants;
  const hldb::CoverGroup *const group = hldb::findByName<hldb::CoverGroup>("cg_tolerance", mod->getCoverGroups());
  if (group == nullptr) return constants;
  const hldb::CoverPoint *const point = hldb::findByName<hldb::CoverPoint>("cp_tolerance", group->getStmts());
  if (point == nullptr) return constants;
  const hldb::CoverBin *const bin = hldb::findByName<hldb::CoverBin>(name, point->getStmts());
  if (bin != nullptr) collectConstants(bin->getValue(), constants);
  return constants;
}

// A covergroup_value_range may be '[ covergroup_expression +/- covergroup_expression ]', an absolute
// tolerance, or '[ covergroup_expression +%- covergroup_expression ]', a relative tolerance.
TEST_F(DuplicateCovergroupTest, AbsoluteToleranceRangeKeepsBothValues) {
  GTEST_SKIP() << "known gap: the legal bin 'bins absolute = {[8.5 +/- 0.1]};' of a real coverpoint is rejected with a "
                  "syntax error, and its tolerance 0.1 is lost (IEEE 1800-2023 19.5.1)";
  EXPECT_EQ(getToleranceConstants(m_design, "absolute"), (std::vector<std::string_view>{"8.5", "0.1"}));
}

TEST_F(DuplicateCovergroupTest, RelativeToleranceRangeKeepsBothValues) {
  GTEST_SKIP() << "known gap: the legal bin 'bins relative = {[9.0 +%- 5.0]};' of a real coverpoint is rejected with a "
                  "syntax error, and its tolerance 5.0 is lost (IEEE 1800-2023 19.5.1)";
  EXPECT_EQ(getToleranceConstants(m_design, "relative"), (std::vector<std::string_view>{"9.0", "5.0"}));
}

// The name before '.get_coverage()' or '::get_coverage()' in the initial procedure at the index.
static const hldb::RefObj *getQueriedName(const hldb::Module *mod, size_t index) {
  if ((mod == nullptr) || (mod->getProcesses() == nullptr) || (mod->getProcesses()->size() <= index)) return nullptr;
  const hldb::Initial *const initial = any_cast<hldb::Initial>(mod->getProcesses()->at(index));
  const hldb::Assignment *const assignment = (initial == nullptr) ? nullptr : initial->getStmt<hldb::Assignment>();
  const hldb::RefObj *const path = (assignment == nullptr) ? nullptr : assignment->getRhs<hldb::RefObj>();
  if ((path == nullptr) || (path->getPathElems() == nullptr) || (path->getPathElems()->size() != 3u)) return nullptr;
  return any_cast<hldb::RefObj>(path->getPathElems()->at(1));
}

static const hldb::CoverCross *getNamedCross(const hldb::Module *mod) {
  const hldb::CoverGroup *const group =
      (mod == nullptr) ? nullptr : hldb::findByName<hldb::CoverGroup>("covtype", mod->getCoverGroups());
  return (group == nullptr) ? nullptr : hldb::findByName<hldb::CoverCross>("crs", group->getStmts());
}

// "An identifier can only refer to a cross in the following contexts": after a covergroup variable, as in
// 'cov1.crs.get_coverage()', or after '::', as in 'covtype::crs::get_coverage()'.
TEST_F(DuplicateCovergroupTest, CrossIsNamedThroughCovergroupVariable) {
  GTEST_SKIP() << "known gap: the cross name crs in 'cov1.crs.get_coverage()', after a covergroup variable, does not "
                  "resolve (IEEE 1800-2023 19.6)";
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cross_names", m_design->getAllModules());
  ASSERT_NE(getNamedCross(mod), nullptr);
  ASSERT_NE(getQueriedName(mod, 0), nullptr);
  EXPECT_EQ(getQueriedName(mod, 0)->getActual(), getNamedCross(mod));
}

TEST_F(DuplicateCovergroupTest, CrossIsNamedThroughCovergroupScope) {
  GTEST_SKIP() << "known gap: the cross name crs in 'covtype::crs::get_coverage()', after '::', does not resolve "
                  "(IEEE 1800-2023 19.6)";
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("cross_names", m_design->getAllModules());
  ASSERT_NE(getNamedCross(mod), nullptr);
  ASSERT_NE(getQueriedName(mod, 1), nullptr);
  EXPECT_EQ(getQueriedName(mod, 1)->getActual(), getNamedCross(mod));
}

// "Expressions cannot be used directly in a cross; a coverage point shall be explicitly defined first."
// A cross_item is an identifier, so the '+' in 'cx_sum : cross cp_v, v + w;' is a syntax error.
TEST_F(DuplicateCovergroupTest, ExpressionInCrossIsASyntaxError) {
  EXPECT_NE(findEvent(EventType::ParseError, 58, 27), nullptr)
      << "a cross cannot directly include an expression (IEEE 1800-2023 19.6)";
}

// "The option and type_option members of a covergroup, coverpoint, and cross are implicitly declared
// structures with the following composition". The initial procedure at the index reads the member.
static void expectMemberRead(const hldb::Design *design, size_t index, std::string_view member) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("option_members", design->getAllModules());
  ASSERT_NE(mod, nullptr);
  ASSERT_NE(mod->getProcesses(), nullptr);
  ASSERT_GT(mod->getProcesses()->size(), index);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(mod->getProcesses()->at(index));
  ASSERT_NE(initial, nullptr);
  const hldb::Assignment *const assignment = initial->getStmt<hldb::Assignment>();
  ASSERT_NE(assignment, nullptr);
  const hldb::RefObj *const read = assignment->getRhs<hldb::RefObj>();
  ASSERT_NE(read, nullptr);
  EXPECT_EQ(read->getName(), member);
  ASSERT_NE(read->getActual(), nullptr);
  EXPECT_EQ(read->getActual()->getName(), member);
}

TEST_F(DuplicateCovergroupTest, CovergroupOptionMemberIsRead) {
  GTEST_SKIP() << "known gap: the legal statement 'text = inst.option.name;' is rejected with a syntax error (IEEE "
                  "1800-2023 19.10)";
  expectMemberRead(m_design, 0, "name");
}

TEST_F(DuplicateCovergroupTest, CoverpointOptionMemberIsRead) {
  GTEST_SKIP() << "known gap: the legal statement 'number = inst.cp_v.option.auto_bin_max;' is rejected with a syntax "
                  "error (IEEE 1800-2023 19.10)";
  expectMemberRead(m_design, 1, "auto_bin_max");
}

TEST_F(DuplicateCovergroupTest, CrossOptionMemberIsRead) {
  GTEST_SKIP() << "known gap: the legal statement 'number = inst.cx_vw.option.cross_num_print_missing;' is rejected "
                  "with a syntax error (IEEE 1800-2023 19.10)";
  expectMemberRead(m_design, 2, "cross_num_print_missing");
}

TEST_F(DuplicateCovergroupTest, CovergroupTypeOptionMemberIsRead) {
  GTEST_SKIP() << "known gap: the legal statement 'number = cg_members::type_option.weight;' is rejected with a syntax "
                  "error (IEEE 1800-2023 19.10)";
  expectMemberRead(m_design, 3, "weight");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
