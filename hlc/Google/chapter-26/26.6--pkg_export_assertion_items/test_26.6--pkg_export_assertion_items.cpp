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
#include <hldb/checker_inst.h>
#include <hldb/design.h>
#include <hldb/let_decl.h>
#include <hldb/let_expr.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the property, sequence, let and checker instances of the design.
class InstanceCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitCheckerInst(const hldb::CheckerInst *object) override { m_objects.emplace_back(object); }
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

  // The instance of class T inside 'scope' whose referenced name is 'name' (the definition name of a
  // checker instance), or nullptr.
  template <typename T>
  static const T *findInstance(const hldb::Any *scope, std::string_view name) {
    InstanceCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      const T *const t = any_cast<T>(object);
      if ((t == nullptr) || !hldb::isAncestor(object, scope)) continue;
      std::string_view written = t->getName();
      if (const hldb::CheckerInst *const ci = any_cast<hldb::CheckerInst>(object)) written = ci->getDefName();
      if (written == name) return t;
    }
    return nullptr;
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

TEST_F(PkgExportAssertionItemsTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0);
}

TEST_F(PkgExportAssertionItemsTest, InstancesInP2BindToP1) {
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Package *const p2 = getPkg("p2");
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);

  const hldb::PropertyInst *const pr = findInstance<hldb::PropertyInst>(p2, "pr");
  ASSERT_NE(pr, nullptr) << "pr(a) in pr2";
  EXPECT_EQ(pr->getPropertyDecl(), hldb::findByName<hldb::PropertyDecl>("pr", p1->getPropertyDecls()));

  const hldb::SequenceInst *const sq = findInstance<hldb::SequenceInst>(p2, "sq");
  ASSERT_NE(sq, nullptr) << "sq(a) in sq2";
  EXPECT_EQ(sq->getSequenceDecl(), hldb::findByName<hldb::SequenceDecl>("sq", p1->getSequenceDecls()));

  const hldb::LetExpr *const le = findInstance<hldb::LetExpr>(p2, "le");
  ASSERT_NE(le, nullptr) << "le(a) in le2";
  EXPECT_EQ(le->getLetDecl(), hldb::findByName<hldb::LetDecl>("le", p1->getLetDecls()));

  const hldb::CheckerInst *const ck = findInstance<hldb::CheckerInst>(p2, "ck");
  ASSERT_NE(ck, nullptr) << "ck c(a) in ck2";
  EXPECT_EQ(ck->getCheckerDecl(), hldb::findByName<hldb::CheckerDecl>("ck", p1->getCheckerDecls()));
}

TEST_F(PkgExportAssertionItemsTest, P2ImportsAllFourFromP1) {
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Package *const p2 = getPkg("p2");
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);
  const hldb::PackageImport *const import = findWildcardImport(p2->getPackageImports(), "p1");
  ASSERT_NE(import, nullptr) << "import p1::* in p2";

  // Sec 26.3: each reference in p2 imports what it names.
  EXPECT_TRUE(hasImported(import, hldb::findByName<hldb::PropertyDecl>("pr", p1->getPropertyDecls())));
  EXPECT_TRUE(hasImported(import, hldb::findByName<hldb::SequenceDecl>("sq", p1->getSequenceDecls())));
  EXPECT_TRUE(hasImported(import, hldb::findByName<hldb::LetDecl>("le", p1->getLetDecls())));
  EXPECT_TRUE(hasImported(import, hldb::findByName<hldb::CheckerDecl>("ck", p1->getCheckerDecls())));
}

TEST_F(PkgExportAssertionItemsTest, InstancesInMBindThroughExport) {
  const hldb::Package *const p1 = getPkg("p1");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::PropertyDecl *const prDecl = hldb::findByName<hldb::PropertyDecl>("pr", p1->getPropertyDecls());
  const hldb::SequenceDecl *const sqDecl = hldb::findByName<hldb::SequenceDecl>("sq", p1->getSequenceDecls());
  const hldb::LetDecl *const leDecl = hldb::findByName<hldb::LetDecl>("le", p1->getLetDecls());
  const hldb::CheckerDecl *const ckDecl = hldb::findByName<hldb::CheckerDecl>("ck", p1->getCheckerDecls());

  // Sec 26.6: p2 exports what it imported from p1.
  const hldb::PropertyInst *const pr = findInstance<hldb::PropertyInst>(m, "pr");
  ASSERT_NE(pr, nullptr) << "pr(a) in m";
  EXPECT_EQ(pr->getPropertyDecl(), prDecl);
  const hldb::SequenceInst *const sq = findInstance<hldb::SequenceInst>(m, "sq");
  ASSERT_NE(sq, nullptr) << "sq(a) in m";
  EXPECT_EQ(sq->getSequenceDecl(), sqDecl);
  const hldb::LetExpr *const le = findInstance<hldb::LetExpr>(m, "le");
  ASSERT_NE(le, nullptr) << "le(1) in m";
  EXPECT_EQ(le->getLetDecl(), leDecl);
  const hldb::CheckerInst *const ck = findInstance<hldb::CheckerInst>(m, "ck");
  ASSERT_NE(ck, nullptr) << "ck c1(a) in m";
  EXPECT_EQ(ck->getCheckerDecl(), ckDecl);

  // Sec 26.3: m imports them through its import of p2.
  const hldb::PackageImport *const import = findWildcardImport(m->getPackageImports(), "p2");
  ASSERT_NE(import, nullptr) << "import p2::* in m";
  EXPECT_TRUE(hasImported(import, prDecl));
  EXPECT_TRUE(hasImported(import, sqDecl));
  EXPECT_TRUE(hasImported(import, leDecl));
  EXPECT_TRUE(hasImported(import, ckDecl));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
