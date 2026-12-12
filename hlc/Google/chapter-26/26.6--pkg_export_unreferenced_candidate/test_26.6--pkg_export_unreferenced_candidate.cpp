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

// IEEE 1800-2023 Sec 26.6: "If the declaration is an unreferenced candidate for import, the export
// shall be considered to be a reference and shall import the declaration into the package following
// the same rules as for a direct import of the name." p2 imports p1::* and exports p1::y (line 29)
// without referencing y; the export imports y into p2, so y (line 34) is visible in m and is p1's
// y.
// Source: tests/Google/chapter-26/26.6--pkg_export_unreferenced_candidate.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_export.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgExportUnreferencedCandidateTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_unreferenced_candidate.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The variable 'name' declared in package 'pkg', or nullptr.
  static const hldb::Variable *getPkgVar(std::string_view pkg, std::string_view name) {
    const hldb::Package *const p = getPkg(pkg);
    return (p == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, p->getVariables());
  }

  // The export of 'item' from package 'name' in 'exports', or nullptr.
  static const hldb::PackageExport *findExport(const hldb::PackageExportCollection *exports, std::string_view name,
                                               std::string_view item) {
    if (exports == nullptr) return nullptr;
    for (const hldb::PackageExport *const exp : *exports) {
      if ((exp->getName() == name) && (exp->getItem() == item)) return exp;
    }
    return nullptr;
  }
};

TEST_F(PkgExportUnreferencedCandidateTest, ExportIsRecorded) {
  const hldb::Package *const scope = getPkg("p2");
  ASSERT_NE(scope, nullptr) << "package p2 not found";
  ASSERT_NE(scope->getPackageExports(), nullptr) << "26.6: the exports of p2 are recorded";
  EXPECT_EQ(scope->getPackageExports()->size(), 1u);
  EXPECT_NE(findExport(scope->getPackageExports(), "p1", "y"), nullptr) << "26.6: export p1::y";
}

TEST_F(PkgExportUnreferencedCandidateTest, YBindsToP1Y) {
  const hldb::Variable *const expected = getPkgVar("p1", "y");
  ASSERT_NE(expected, nullptr) << "p1's y not found";
  const hldb::Module *const scope = getModule("m");
  ASSERT_NE(scope, nullptr) << "m not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("b", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable b not found in m";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "b is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.6: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.6: y reaches m through p2's export of p1::y";
}

TEST_F(PkgExportUnreferencedCandidateTest, NoErrors) {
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
