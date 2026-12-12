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

// IEEE 1800-2023 Sec 26.3, the example module top2: q's teeth_t, ORIGINAL and FALSE are imported
// explicitly (line 33), so "Direct reference to FALSE refers to the FALSE enumeration literal
// imported from q" (line 38): the explicit import is locally visible and takes precedence over the
// wildcard import of p, which also offers a FALSE.
// Source: tests/Google/chapter-26/26.3--pkg_enum_literal_import.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/func_call.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/ref_obj.h>
#include <hldb/typedef.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

namespace hlc {

// Collects the assignments, function calls and references of the design.
class LineCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitAssignment(const hldb::Assignment *object) override { m_objects.emplace_back(object); }
  void visitFuncCall(const hldb::FuncCall *object) override { m_objects.emplace_back(object); }
  void visitRefObj(const hldb::RefObj *object) override { m_objects.emplace_back(object); }
};

class PkgEnumLiteralImportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_enum_literal_import.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // The literal 'literal' of the enum typedef 'type' declared in package 'pkg', or nullptr.
  static const hldb::EnumConst *getLiteral(std::string_view pkg, std::string_view type, std::string_view literal) {
    const hldb::Package *const p = getPkg(pkg);
    if (p == nullptr) return nullptr;
    const hldb::Typedef *const td = hldb::findByName<hldb::Typedef>(type, p->getTypedefs());
    if (td == nullptr) return nullptr;
    const hldb::EnumTypespec *const ets = hldb::getActual<hldb::EnumTypespec>(td->getAlias());
    if ((ets == nullptr) || (ets->getEnum() == nullptr)) return nullptr;
    return hldb::findByName<hldb::EnumConst>(literal, ets->getEnum()->getEnumConsts());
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

  // The first object of class T that starts on 'line' (any column), or nullptr.
  template <typename T>
  static const T *findOnLine(uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      if (const T *const t = any_cast<T>(object)) return t;
    }
    return nullptr;
  }

  // The reference named 'name' that starts on 'line', or nullptr.
  static const hldb::RefObj *findRef(std::string_view name, uint32_t line) {
    LineCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      if (object->getStartLine() != line) continue;
      const hldb::RefObj *const ref = any_cast<hldb::RefObj>(object);
      if ((ref != nullptr) && (ref->getName() == name)) return ref;
    }
    return nullptr;
  }
};

TEST_F(PkgEnumLiteralImportTest, ImportsAreRecorded) {
  const hldb::Module *const top2 = getModule("top2");
  ASSERT_NE(top2, nullptr) << "module top2 not found";
  ASSERT_NE(top2->getPackageImports(), nullptr);
  EXPECT_EQ(top2->getPackageImports()->size(), 4u);
  EXPECT_NE(findImport(top2->getPackageImports(), "p", "*"), nullptr) << "import p::*;";
  EXPECT_NE(findImport(top2->getPackageImports(), "q", "teeth_t"), nullptr) << "q::teeth_t";
  EXPECT_NE(findImport(top2->getPackageImports(), "q", "ORIGINAL"), nullptr) << "q::ORIGINAL";
  EXPECT_NE(findImport(top2->getPackageImports(), "q", "FALSE"), nullptr) << "q::FALSE";

  // Sec 26.3, 37.12 detail 4: an import lists only what a reference actually imported through it.
  const auto isEmpty = [](const hldb::PackageImport *import) {
    return (import->getImportedItems() == nullptr) || import->getImportedItems()->empty();
  };

  const hldb::PackageImport *const teeth = findImport(top2->getPackageImports(), "q", "teeth_t");
  ASSERT_NE(teeth, nullptr) << "q::teeth_t";
  ASSERT_NE(teeth->getImportedItems(), nullptr) << "26.3: 'teeth_t myteeth;' (line 35) imports q's teeth_t";
  ASSERT_EQ(teeth->getImportedItems()->size(), 1u);
  EXPECT_EQ(teeth->getImportedItems()->at(0)->getName(), std::string_view("teeth_t"));

  const hldb::PackageImport *const literal = findImport(top2->getPackageImports(), "q", "FALSE");
  ASSERT_NE(literal, nullptr) << "q::FALSE";
  ASSERT_NE(literal->getImportedItems(), nullptr) << "26.3: FALSE (line 38) imports q's FALSE";
  ASSERT_EQ(literal->getImportedItems()->size(), 1u);
  EXPECT_EQ(literal->getImportedItems()->at(0), getLiteral("q", "teeth_t", "FALSE"));

  const hldb::PackageImport *const original = findImport(top2->getPackageImports(), "q", "ORIGINAL");
  ASSERT_NE(original, nullptr) << "q::ORIGINAL";
  EXPECT_TRUE(isEmpty(original)) << "26.3: ORIGINAL is never referenced";

  const hldb::PackageImport *const wildcard = findImport(top2->getPackageImports(), "p", "*");
  ASSERT_NE(wildcard, nullptr) << "import p::*;";
  EXPECT_TRUE(isEmpty(wildcard)) << "26.3: nothing of p is referenced; FALSE is q's";
}

TEST_F(PkgEnumLiteralImportTest, FalseBindsToQLiteral) {
  const hldb::EnumConst *const expected = getLiteral("q", "teeth_t", "FALSE");
  ASSERT_NE(expected, nullptr) << "literal FALSE of q::teeth_t not found";
  const hldb::Assignment *const assign = findOnLine<hldb::Assignment>(38);
  ASSERT_NE(assign, nullptr) << "assignment on line 38 not found";
  const hldb::Any *const actual = hldb::getActual(assign->getRhs());
  ASSERT_NE(actual, nullptr) << "26.3: the right-hand side on line 38 resolves";
  EXPECT_EQ(actual, expected) << "26.3: the right-hand side on line 38 is q's FALSE";
}

TEST_F(PkgEnumLiteralImportTest, NoErrors) {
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
