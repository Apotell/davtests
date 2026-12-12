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

// IEEE 1800-2023 Sec 26.6: p3 imports and exports p1::* but never references y, so p1's y is not
// exported. In m, the wildcard imports of p3 and p4 therefore do not both offer y (Sec 26.5, Table 26-1:
// no ambiguity): y (line 39) is p4's y, imported through "import p4::*".
// Source: tests/Google/chapter-26/26.6--pkg_export_unreferenced_rebind.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgExportUnreferencedRebindTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_unreferenced_rebind.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Variable *getPkgVar(std::string_view pkg, std::string_view name) {
    const hldb::Package *const p = hldb::findByName<hldb::Package>(pkg, m_design->getAllPackages());
    return (p == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, p->getVariables());
  }

  // The wildcard import of package 'name' in 'imports', or nullptr.
  static const hldb::PackageImport *findWildcardImport(const hldb::PackageImportCollection *imports,
                                                       std::string_view name) {
    if (imports == nullptr) return nullptr;
    for (const hldb::PackageImport *const import : *imports) {
      if ((import->getName() == name) && (import->getItem() == std::string_view("*"))) return import;
    }
    return nullptr;
  }
};

TEST_F(PkgExportUnreferencedRebindTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0) << "26.5/26.6: y is not ambiguous, p3 does not export it";
}

TEST_F(PkgExportUnreferencedRebindTest, YBindsToP4) {
  const hldb::Variable *const expected = getPkgVar("p4", "y");
  ASSERT_NE(expected, nullptr) << "p4's y not found";
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", m->getVariables());
  ASSERT_NE(b, nullptr) << "variable b not found in m";
  const hldb::RefObj *const ref = b->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "b is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.3: y resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.6: p3 does not export p1's y, so y is p4's";
}

TEST_F(PkgExportUnreferencedRebindTest, YImportedThroughP4) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(m, nullptr);

  const hldb::PackageImport *const p4 = findWildcardImport(m->getPackageImports(), "p4");
  ASSERT_NE(p4, nullptr) << "import p4::* in m";
  ASSERT_NE(p4->getImportedItems(), nullptr) << "26.3: y (line 39) imports p4's y";
  ASSERT_EQ(p4->getImportedItems()->size(), 1u);
  EXPECT_EQ(p4->getImportedItems()->at(0), getPkgVar("p4", "y"));

  const hldb::PackageImport *const p3 = findWildcardImport(m->getPackageImports(), "p3");
  ASSERT_NE(p3, nullptr) << "import p3::* in m";
  EXPECT_TRUE((p3->getImportedItems() == nullptr) || p3->getImportedItems()->empty()) << "26.6: p3 offers no y";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
