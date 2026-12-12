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

// IEEE 1800-2023 Sec 24.6: an anonymous program may declare a covergroup, which shares the name
// space of the enclosing package. Covergroup cg (line 25) therefore belongs to package pkg.
// Sec 19.8.1: the formal v of "with function sample(bit [3:0] v)" is visible in the covergroup, so
// coverpoint v (line 26) refers to it.
// Source: tests/Google/chapter-24/24.6--anonymous_program_covergroup.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/cover_group.h>
#include <hldb/cover_point.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class AnonymousProgramCovergroupTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_covergroup.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::CoverGroup *getCg() {
    const hldb::Package *const pkg = hldb::findByDefName<hldb::Package>("pkg", m_design->getAllPackages());
    if (pkg == nullptr) return nullptr;
    return hldb::findByName<hldb::CoverGroup>("cg", pkg->getCoverGroups());
  }
};

TEST_F(AnonymousProgramCovergroupTest, CovergroupBelongsToPackage) {
  const hldb::CoverGroup *const cg = getCg();
  ASSERT_NE(cg, nullptr) << "24.6: covergroup cg is in the name space of package pkg";
  EXPECT_EQ(cg->getParent()->getAnyType(), hldb::AnyType::Package);
  EXPECT_EQ(cg->getStartLine(), 25u);
}

TEST_F(AnonymousProgramCovergroupTest, CoverpointRefersToSampleFormal) {
  const hldb::CoverGroup *const cg = getCg();
  ASSERT_NE(cg, nullptr) << "covergroup cg not found";
  ASSERT_NE(cg->getStmts(), nullptr);
  const hldb::CoverPoint *point = nullptr;
  for (const hldb::Any *const stmt : *cg->getStmts()) {
    if ((point = any_cast<hldb::CoverPoint>(stmt)) != nullptr) break;
  }
  ASSERT_NE(point, nullptr) << "coverpoint v not found";
  const hldb::RefObj *const ref = point->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "coverpoint v is a reference";
  EXPECT_EQ(ref->getName(), std::string_view("v"));
  ASSERT_NE(ref->getActual(), nullptr) << "19.8.1: v refers to the sample formal";
  EXPECT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::IODecl) << "the formal v is an io declaration";
  EXPECT_EQ(ref->getActual()->getStartLine(), 25u) << "the formal v of sample, line 25";
  const hldb::Function *const sample = cg->getCoverageEvent<hldb::Function>();
  ASSERT_NE(sample, nullptr) << "19.8.1: 'with function sample' declares the sample method";
  EXPECT_EQ(ref->getActual()->getParent(), sample) << "v is a formal of sample, not of the covergroup";
}

TEST_F(AnonymousProgramCovergroupTest, NoErrors) {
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
