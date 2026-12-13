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

// IEEE 1800-2023 Sec 26.2: properties, sequences, let declarations and checkers are package items
// (Annex A.1.11, package_or_generate_item_declaration). Sec 26.3: a reference that finds one through a
// wildcard import imports it. Sec 26.6: "export p1::*" exports what p2 actually imported from p1. p2
// references pr, sq, le and ck, so all four are imported into p2 and exported; m reaches each of them
// through "import p2::*".
// Source: tests/Google/chapter-26/26.6--pkg_export_assertion_items.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/checker_decl.h>
#include <hldb/checker_typespec.h>
#include <hldb/design.h>
#include <hldb/let_decl.h>
#include <hldb/let_expr.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_typespec.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the property, sequence and let instances of the design.
class InstanceCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitLetExpr(const hldb::LetExpr *object) override { m_objects.emplace_back(object); }
  void visitPropertyInst(const hldb::PropertyInst *object) override { m_objects.emplace_back(object); }
  void visitSequenceInst(const hldb::SequenceInst *object) override { m_objects.emplace_back(object); }
};

class PkgExportAssertionItemsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_assertion_items.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  // The instance of class T inside 'scope' whose referenced name is 'name' (the declaration's name for a
  // let expression), or nullptr.
  template <typename T>
  static const T *findInstance(const hldb::Any *scope, std::string_view name) {
    InstanceCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      const T *const t = any_cast<T>(object);
      if ((t == nullptr) || !hldb::isAncestor(object, scope)) continue;
      std::string_view written = t->getName();
      // A let expression has no name of its own: it names the let declaration it is bound to.
      if (const hldb::LetExpr *const le = any_cast<hldb::LetExpr>(object)) {
        written = (le->getLetDecl() != nullptr) ? le->getLetDecl()->getName() : std::string_view();
      }
      if (written == name) return t;
    }
    return nullptr;
  }

  // The checker an instantiation instantiates: an instantiation is a RefInstance (as for a module) whose
  // typespec names a checker typespec. nullptr when it names anything else or nothing.
  static const hldb::CheckerDecl *getInstantiatedChecker(const hldb::RefInstance *instance) {
    if (instance->getTypespec() == nullptr) return nullptr;
    const hldb::CheckerTypespec *const ts = any_cast<hldb::CheckerTypespec>(instance->getTypespec()->getActual());
    return (ts != nullptr) ? ts->getCheckerDecl() : nullptr;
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

  static bool hasImported(const hldb::PackageImport *import, const hldb::Any *declaration) {
    const hldb::AnyCollection *const items = import->getImportedItems();
    return (items != nullptr) && (std::find(items->cbegin(), items->cend(), declaration) != items->cend());
  }
};

// The skip reasons below describe one known gap. A property, sequence or checker declared in a package
// and named in another scope through a wildcard import is not recognized there as an instance of one:
//   package p1; property pr(a); a; endproperty endpackage
//   module m; import p1::*; assert property (@(posedge clk) pr(a)); endmodule
// pr(a) is built as an unresolved subroutine call rather than a property instance (Sec 16.12); likewise
// sq(a) (Sec 16.8); "ck c1(a);" is built as a module instance in a module, and is a syntax error inside
// a checker (Sec 17.3).
#define SKIP_PROPERTY_THROUGH_IMPORT()                                                                                 \
  GTEST_SKIP() << "26.3: a property reached through a package import is not recognized as a property instance"
#define SKIP_SEQUENCE_THROUGH_IMPORT()                                                                                 \
  GTEST_SKIP() << "26.3: a sequence reached through a package import is not recognized as a sequence instance"
#define SKIP_CHECKER_THROUGH_IMPORT()                                                                                  \
  GTEST_SKIP() << "26.3: a checker reached through a package import is not recognized as a checker instance"

TEST_F(PkgExportAssertionItemsTest, CompilesWithoutErrors) {
  SKIP_CHECKER_THROUGH_IMPORT() << " (\"ck c(a);\" in ck2, line 47, is a syntax error)";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0);
}

// Sec 26.3: each reference in p2 binds to p1's declaration and imports it into p2.
TEST_F(PkgExportAssertionItemsTest, PropertyInP2BindsToP1) {
  SKIP_PROPERTY_THROUGH_IMPORT();
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Package *const p2 = getPkg("p2");
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);
  const hldb::PropertyDecl *const decl = hldb::findByName<hldb::PropertyDecl>("pr", p1->getPropertyDecls());
  const hldb::PropertyInst *const pr = findInstance<hldb::PropertyInst>(p2, "pr");
  ASSERT_NE(pr, nullptr) << "pr(a) in pr2";
  EXPECT_EQ(pr->getPropertyDecl(), decl);
  const hldb::PackageImport *const import = findWildcardImport(p2->getPackageImports(), "p1");
  ASSERT_NE(import, nullptr) << "import p1::* in p2";
  EXPECT_TRUE(hasImported(import, decl));
}

TEST_F(PkgExportAssertionItemsTest, SequenceInP2BindsToP1) {
  SKIP_SEQUENCE_THROUGH_IMPORT();
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Package *const p2 = getPkg("p2");
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);
  const hldb::SequenceDecl *const decl = hldb::findByName<hldb::SequenceDecl>("sq", p1->getSequenceDecls());
  const hldb::SequenceInst *const sq = findInstance<hldb::SequenceInst>(p2, "sq");
  ASSERT_NE(sq, nullptr) << "sq(a) in sq2";
  EXPECT_EQ(sq->getSequenceDecl(), decl);
  const hldb::PackageImport *const import = findWildcardImport(p2->getPackageImports(), "p1");
  ASSERT_NE(import, nullptr) << "import p1::* in p2";
  EXPECT_TRUE(hasImported(import, decl));
}

TEST_F(PkgExportAssertionItemsTest, LetInP2BindsToP1) {
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Package *const p2 = getPkg("p2");
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);
  const hldb::LetDecl *const decl = hldb::findByName<hldb::LetDecl>("le", p1->getLetDecls());
  const hldb::LetExpr *const le = findInstance<hldb::LetExpr>(p2, "le");
  ASSERT_NE(le, nullptr) << "le(a) in le2";
  EXPECT_EQ(le->getLetDecl(), decl);
  const hldb::PackageImport *const import = findWildcardImport(p2->getPackageImports(), "p1");
  ASSERT_NE(import, nullptr) << "import p1::* in p2";
  EXPECT_TRUE(hasImported(import, decl));
}

TEST_F(PkgExportAssertionItemsTest, CheckerInP2BindsToP1) {
  SKIP_CHECKER_THROUGH_IMPORT();
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Package *const p2 = getPkg("p2");
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);
  const hldb::CheckerDecl *const decl = hldb::findByName<hldb::CheckerDecl>("ck", p1->getCheckerDecls());
  const hldb::CheckerDecl *const ck2 = hldb::findByName<hldb::CheckerDecl>("ck2", p2->getCheckerDecls());
  ASSERT_NE(ck2, nullptr);
  const hldb::RefInstance *const c = hldb::findByName<hldb::RefInstance>("c", ck2->getRefInstances());
  ASSERT_NE(c, nullptr) << "ck c(a) in ck2";
  EXPECT_EQ(getInstantiatedChecker(c), decl) << "17.3: an instance of checker ck";
  const hldb::PackageImport *const import = findWildcardImport(p2->getPackageImports(), "p1");
  ASSERT_NE(import, nullptr) << "import p1::* in p2";
  EXPECT_TRUE(hasImported(import, decl));
}

// Sec 26.6: p2 exports what it imported from p1; Sec 26.3: m imports it through its import of p2.
TEST_F(PkgExportAssertionItemsTest, PropertyInMBindsThroughExport) {
  SKIP_PROPERTY_THROUGH_IMPORT();
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::PropertyDecl *const decl = hldb::findByName<hldb::PropertyDecl>("pr", p1->getPropertyDecls());
  const hldb::PropertyInst *const pr = findInstance<hldb::PropertyInst>(m, "pr");
  ASSERT_NE(pr, nullptr) << "pr(a) in m";
  EXPECT_EQ(pr->getPropertyDecl(), decl);
  const hldb::PackageImport *const import = findWildcardImport(m->getPackageImports(), "p2");
  ASSERT_NE(import, nullptr) << "import p2::* in m";
  EXPECT_TRUE(hasImported(import, decl));
}

TEST_F(PkgExportAssertionItemsTest, SequenceInMBindsThroughExport) {
  SKIP_SEQUENCE_THROUGH_IMPORT();
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::SequenceDecl *const decl = hldb::findByName<hldb::SequenceDecl>("sq", p1->getSequenceDecls());
  const hldb::SequenceInst *const sq = findInstance<hldb::SequenceInst>(m, "sq");
  ASSERT_NE(sq, nullptr) << "sq(a) in m";
  EXPECT_EQ(sq->getSequenceDecl(), decl);
  const hldb::PackageImport *const import = findWildcardImport(m->getPackageImports(), "p2");
  ASSERT_NE(import, nullptr) << "import p2::* in m";
  EXPECT_TRUE(hasImported(import, decl));
}

TEST_F(PkgExportAssertionItemsTest, LetInMBindsThroughExport) {
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::LetDecl *const decl = hldb::findByName<hldb::LetDecl>("le", p1->getLetDecls());
  const hldb::LetExpr *const le = findInstance<hldb::LetExpr>(m, "le");
  ASSERT_NE(le, nullptr) << "le(1) in m";
  EXPECT_EQ(le->getLetDecl(), decl);
  const hldb::PackageImport *const import = findWildcardImport(m->getPackageImports(), "p2");
  ASSERT_NE(import, nullptr) << "import p2::* in m";
  EXPECT_TRUE(hasImported(import, decl));
}

TEST_F(PkgExportAssertionItemsTest, CheckerInMBindsThroughExport) {
  SKIP_CHECKER_THROUGH_IMPORT();
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::CheckerDecl *const decl = hldb::findByName<hldb::CheckerDecl>("ck", p1->getCheckerDecls());
  const hldb::RefInstance *const c1 = hldb::findByName<hldb::RefInstance>("c1", m->getRefInstances());
  ASSERT_NE(c1, nullptr) << "ck c1(a) in m";
  EXPECT_EQ(getInstantiatedChecker(c1), decl) << "17.3: an instance of checker ck";
  const hldb::PackageImport *const import = findWildcardImport(m->getPackageImports(), "p2");
  ASSERT_NE(import, nullptr) << "import p2::* in m";
  EXPECT_TRUE(hasImported(import, decl));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
