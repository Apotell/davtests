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

// Test for tests/Google/chapter-26/26.6--package-export.sv
//
// THE SOURCE (the examples of IEEE 1800-2023 Sec 26.6, without the
// deliberately illegal package p6)
//
//   package p1; int x, y; endpackage
//   package p2; import p1::x; export p1::*; endpackage
//   package p3; import p1::*; import p2::*; export p2::*; int q = x; endpackage
//   package p4; import p1::*; export p1::*; int y = x; endpackage
//   package p5; import p4::*; import p1::*; export p1::x; export p4::x; endpackage
//   package p7; int y; endpackage
//   package p8; export *::*; import p7::y; import p1::x; endpackage
//   module top; import p2::*; import p4::*; int y = x; endmodule
//
// WHAT THE LRM SAYS ABOUT IT (Sec 26.6)
//
// "By default, declarations imported into a package are not visible by way
// of subsequent imports of that package." A package export declaration
// makes declarations the package imports visible to whoever imports the
// package: "export p1::*;" exports every declaration imported from p1,
// "export *::*;" every declaration imported from any package, and
// "export p1::x;" the declaration x imported from p1.
//
// So in top, x is found through "import p2::*" (p2 imports p1::x and
// exports it) and through "import p4::*" (p4 references x from p1 and
// exports p1::*); both are the same declaration, p1's x, so the reference is
// legal and binds to it. In p3, x is found through its own "import p1::*"
// and through p2's export; again both are p1's x.
//
// WHAT IS CHECKED
//
//   - each package and the module record the import declarations as
//     written: one PackageImport per package_import_item, named after the
//     package imported from, whose item is the imported identifier or "*"
//   - each package records the export declarations as written: one
//     PackageExport per item, named after the package exported from ("*"
//     for "export *::*;"), whose item is the exported identifier or "*";
//     p1 and p7 export nothing
//   - top's y, p3's q and p4's y are initialized with a reference to x that
//     binds to p1's variable x
//   - the source is legal: no fatal, syntax or error diagnostic
//
// WHAT IS NOT CHECKED, AND WHY
//
//   - Sec 26.6 also says an export of the form "export p2::*;" makes
//     available only the declarations the package actually imported. In p3,
//     p1's y is a candidate for import through "import p1::*" and through
//     "import p2::*", but p3 never references y, so y is not imported into
//     p3 and "export p2::*;" does not make it available to an importer of
//     p3. HLC currently treats every such candidate as exported: in
//       module m; import p3::*; int z = y; endmodule
//     HLC binds y to p1's y, where the standard leaves y undeclared. Nothing
//     in this source looks y up through p3, so the model of this source
//     offers nothing to assert this on.
//   - The import that "export p1::x;" implies in p5 when x is not otherwise
//     imported: p5 imports p1::* explicitly, and the model records the
//     written declarations only, so only the written imports of p5 are
//     looked for (not their count).

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_export.h>
#include <hldb/package_import.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <cstddef>
#include <string_view>

namespace hlc {

class PackageExportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--package-export.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // p1's variable x, the declaration every reference to x in this source
  // resolves to.
  static const hldb::Variable *getP1X() {
    const hldb::Package *const p1 = getPkg("p1");
    return (p1 == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("x", p1->getVariables());
  }

  // The import of 'item' from package 'name' in 'imports', or nullptr.
  static const hldb::PackageImport *findImport(const hldb::PackageImportCollection *imports, std::string_view name,
                                               std::string_view item) {
    if (imports == nullptr) return nullptr;
    for (const hldb::PackageImport *const imp : *imports) {
      if ((imp->getName() == name) && (imp->getItem() == item)) return imp;
    }
    return nullptr;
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

  static size_t countImports(const hldb::PackageImportCollection *imports) {
    return (imports == nullptr) ? 0u : imports->size();
  }

  static size_t countExports(const hldb::PackageExportCollection *exports) {
    return (exports == nullptr) ? 0u : exports->size();
  }

  // Verifies that the initializer of the variable named 'var' in
  // 'variables' (the variables of 'where') is a reference to x bound to p1's
  // variable x.
  static void ExpectInitializerBindsToP1X(const hldb::VariableCollection *variables, std::string_view var,
                                          std::string_view where) {
    const hldb::Variable *const p1x = getP1X();
    ASSERT_NE(p1x, nullptr) << "p1's variable x not found";
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(var, variables);
    ASSERT_NE(v, nullptr) << "variable '" << var << "' not found in " << where;
    ASSERT_NE(v->getExpr(), nullptr) << where << "'s '" << var << "' is declared with an initializer";
    const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
    ASSERT_NE(ref, nullptr) << "the initializer of " << where << "'s '" << var << "' is a reference";
    EXPECT_EQ(ref->getName(), std::string_view("x"));
    ASSERT_NE(ref->getActual(), nullptr) << "26.6: x in " << where << " resolves";
    EXPECT_EQ(ref->getActual(), p1x) << "26.6: x in " << where << " is p1's variable x";
  }
};

// ---------------------------------------------------------------------------
// Packages and their declarations
// ---------------------------------------------------------------------------

TEST_F(PackageExportTest, AllPackagesExist) {
  for (std::string_view name : {"p1", "p2", "p3", "p4", "p5", "p7", "p8"}) {
    EXPECT_NE(getPkg(name), nullptr) << "package '" << name << "' not found";
  }
  EXPECT_NE(getTop(), nullptr) << "module 'top' not found";
}

TEST_F(PackageExportTest, P1DeclaresXAndYAndNeitherImportsNorExports) {
  const hldb::Package *const p1 = getPkg("p1");
  ASSERT_NE(p1, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("x", p1->getVariables()), nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("y", p1->getVariables()), nullptr);
  EXPECT_EQ(countImports(p1->getPackageImports()), 0u);
  EXPECT_EQ(countExports(p1->getPackageExports()), 0u);
}

// package p2; import p1::x; export p1::*; endpackage
TEST_F(PackageExportTest, P2ImportsP1XAndExportsAllOfP1) {
  const hldb::Package *const p2 = getPkg("p2");
  ASSERT_NE(p2, nullptr);
  EXPECT_EQ(countImports(p2->getPackageImports()), 1u);
  EXPECT_NE(findImport(p2->getPackageImports(), "p1", "x"), nullptr) << "26.3: 'import p1::x;'";
  EXPECT_EQ(countExports(p2->getPackageExports()), 1u);
  EXPECT_NE(findExport(p2->getPackageExports(), "p1", "*"), nullptr) << "26.6: 'export p1::*;'";
}

// package p3; import p1::*; import p2::*; export p2::*; int q = x; endpackage
TEST_F(PackageExportTest, P3ImportsP1AndP2AndExportsAllOfP2) {
  const hldb::Package *const p3 = getPkg("p3");
  ASSERT_NE(p3, nullptr);
  EXPECT_EQ(countImports(p3->getPackageImports()), 2u);
  EXPECT_NE(findImport(p3->getPackageImports(), "p1", "*"), nullptr) << "26.3: 'import p1::*;'";
  EXPECT_NE(findImport(p3->getPackageImports(), "p2", "*"), nullptr) << "26.3: 'import p2::*;'";
  EXPECT_EQ(countExports(p3->getPackageExports()), 1u);
  EXPECT_NE(findExport(p3->getPackageExports(), "p2", "*"), nullptr) << "26.6: 'export p2::*;'";
}

TEST_F(PackageExportTest, P3QInitializerBindsToP1X) {
  const hldb::Package *const p3 = getPkg("p3");
  ASSERT_NE(p3, nullptr);
  ExpectInitializerBindsToP1X(p3->getVariables(), "q", "p3");
}

// package p4; import p1::*; export p1::*; int y = x; endpackage
TEST_F(PackageExportTest, P4ImportsAndExportsAllOfP1) {
  const hldb::Package *const p4 = getPkg("p4");
  ASSERT_NE(p4, nullptr);
  EXPECT_EQ(countImports(p4->getPackageImports()), 1u);
  EXPECT_NE(findImport(p4->getPackageImports(), "p1", "*"), nullptr) << "26.3: 'import p1::*;'";
  EXPECT_EQ(countExports(p4->getPackageExports()), 1u);
  EXPECT_NE(findExport(p4->getPackageExports(), "p1", "*"), nullptr) << "26.6: 'export p1::*;'";
}

TEST_F(PackageExportTest, P4YInitializerBindsToP1X) {
  const hldb::Package *const p4 = getPkg("p4");
  ASSERT_NE(p4, nullptr);
  ExpectInitializerBindsToP1X(p4->getVariables(), "y", "p4");
}

// package p5; import p4::*; import p1::*; export p1::x; export p4::x; endpackage
TEST_F(PackageExportTest, P5ImportsP4AndP1AndExportsXFromBoth) {
  const hldb::Package *const p5 = getPkg("p5");
  ASSERT_NE(p5, nullptr);
  EXPECT_NE(findImport(p5->getPackageImports(), "p4", "*"), nullptr) << "26.3: 'import p4::*;'";
  EXPECT_NE(findImport(p5->getPackageImports(), "p1", "*"), nullptr) << "26.3: 'import p1::*;'";
  EXPECT_EQ(countExports(p5->getPackageExports()), 2u);
  EXPECT_NE(findExport(p5->getPackageExports(), "p1", "x"), nullptr) << "26.6: 'export p1::x;'";
  EXPECT_NE(findExport(p5->getPackageExports(), "p4", "x"), nullptr) << "26.6: 'export p4::x;'";
}

TEST_F(PackageExportTest, P7DeclaresYAndNeitherImportsNorExports) {
  const hldb::Package *const p7 = getPkg("p7");
  ASSERT_NE(p7, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("y", p7->getVariables()), nullptr);
  EXPECT_EQ(countImports(p7->getPackageImports()), 0u);
  EXPECT_EQ(countExports(p7->getPackageExports()), 0u);
}

// package p8; export *::*; import p7::y; import p1::x; endpackage
TEST_F(PackageExportTest, P8ExportsEverythingAndImportsP7YAndP1X) {
  const hldb::Package *const p8 = getPkg("p8");
  ASSERT_NE(p8, nullptr);
  EXPECT_EQ(countExports(p8->getPackageExports()), 1u);
  EXPECT_NE(findExport(p8->getPackageExports(), "*", "*"), nullptr) << "26.6: 'export *::*;'";
  EXPECT_EQ(countImports(p8->getPackageImports()), 2u);
  EXPECT_NE(findImport(p8->getPackageImports(), "p7", "y"), nullptr) << "26.3: 'import p7::y;'";
  EXPECT_NE(findImport(p8->getPackageImports(), "p1", "x"), nullptr) << "26.3: 'import p1::x;'";
}

// ---------------------------------------------------------------------------
// module top; import p2::*; import p4::*; int y = x; endmodule
// ---------------------------------------------------------------------------

TEST_F(PackageExportTest, TopImportsAllOfP2AndP4) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(countImports(top->getPackageImports()), 2u);
  EXPECT_NE(findImport(top->getPackageImports(), "p2", "*"), nullptr) << "26.3: 'import p2::*;'";
  EXPECT_NE(findImport(top->getPackageImports(), "p4", "*"), nullptr) << "26.3: 'import p4::*;'";
}

TEST_F(PackageExportTest, TopYInitializerBindsToP1XThroughExports) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ExpectInitializerBindsToP1X(top->getVariables(), "y", "top");
}

TEST_F(PackageExportTest, NoFatalSyntaxOrErrorDiagnostics) {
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
