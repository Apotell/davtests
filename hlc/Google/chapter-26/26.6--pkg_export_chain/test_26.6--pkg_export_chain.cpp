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

// IEEE 1800-2023 Sec 26.6: "An import of a declaration made visible through an export is equivalent
// to an import of the original declaration." p2 imports and exports p1::x; p3 imports x from p2
// (line 33) and exports p2::x (line 34). In m, x (line 39) is p1's x.
// Source: tests/Google/chapter-26/26.6--pkg_export_chain.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_export.h>
#include <hldb/package_import.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgExportChainTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_chain.hlc"}); }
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

TEST_F(PkgExportChainTest, P3ExportIsRecorded) {
  const hldb::Package *const scope = getPkg("p3");
  ASSERT_NE(scope, nullptr) << "package p3 not found";
  ASSERT_NE(scope->getPackageExports(), nullptr) << "26.6: the exports of p3 are recorded";
  EXPECT_EQ(scope->getPackageExports()->size(), 1u);
  EXPECT_NE(findExport(scope->getPackageExports(), "p2", "x"), nullptr) << "26.6: export p2::x";
}

TEST_F(PkgExportChainTest, XBindsToP1X) {
  const hldb::Variable *const expected = getPkgVar("p1", "x");
  ASSERT_NE(expected, nullptr) << "p1's x not found";
  const hldb::Module *const scope = getModule("m");
  ASSERT_NE(scope, nullptr) << "m not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("a", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable a not found in m";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "a is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.6: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.6: x reaches m through p3 and p2 and is p1's x";

  // Sec 26.3, 37.12 detail 4: what m imports through 'import p3::*;' is p1's x itself, the declaration
  // the export chain makes visible.
  ASSERT_NE(scope->getPackageImports(), nullptr);
  ASSERT_EQ(scope->getPackageImports()->size(), 1u);
  const hldb::PackageImport *const import = scope->getPackageImports()->at(0);
  EXPECT_EQ(import->getName(), std::string_view("p3"));
  ASSERT_NE(import->getImportedItems(), nullptr) << "26.3: the reference to x imports it through 'import p3::*;'";
  ASSERT_EQ(import->getImportedItems()->size(), 1u);
  EXPECT_EQ(import->getImportedItems()->at(0), expected) << "26.6: the imported declaration is p1's x";
}

TEST_F(PkgExportChainTest, NoErrors) {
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
