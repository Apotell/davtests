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

// IEEE 1800-2023 Sec 26.5, Table 26-1 (scoping rules for package importation), with the packages of
// the standard: package p declares "typedef enum { FALSE, TRUE } BOOL;" and "const BOOL c =
// FALSE;", package q declares "const int c = 0;". Row "import p::c;", column "wildcard import of c
// (import q::*)", no prior reference to c: "direct reference to c refers to the c imported from
// package p." Module m imports q::* (line 33), then p::c (line 34); the reference on line 37 comes
// after both.
// Source: tests/Google/chapter-26/26.5--pkg_explicit_after_wildcard.sv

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
#include <hldb/variable.h>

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

class PkgExplicitAfterWildcardTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.5--pkg_explicit_after_wildcard.hlc"}); }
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

  // The variable 'name' declared in package 'pkg', or nullptr.
  static const hldb::Variable *getPkgVar(std::string_view pkg, std::string_view name) {
    const hldb::Package *const p = getPkg(pkg);
    return (p == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, p->getVariables());
  }

  // The import declaration of 'scope' importing 'item' (or "*") from package 'pkg', or nullptr.
  static const hldb::PackageImport *getImport(const hldb::Module *scope, std::string_view pkg,
                                              std::string_view item) {
    if ((scope == nullptr) || (scope->getPackageImports() == nullptr)) return nullptr;
    for (const hldb::PackageImport *const import : *scope->getPackageImports()) {
      if ((import->getName() == pkg) && (import->getItem() == item)) return import;
    }
    return nullptr;
  }

  // The variable c declared in module m, or nullptr.
  static const hldb::Variable *getLocalC() {
    const hldb::Module *const m = getModule("m");
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("c", m->getVariables());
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

TEST_F(PkgExplicitAfterWildcardTest, DirectCIsPackageC) {
  const hldb::Any *const expected = getPkgVar("p", "c");
  ASSERT_NE(expected, nullptr) << "p's c not found";
  const hldb::RefObj *const r = findRef("c", 37);
  ASSERT_NE(r, nullptr) << "reference to c on line 37 not found";
  ASSERT_NE(r->getActual(), nullptr) << "26.5: c on line 37 resolves";
  EXPECT_EQ(r->getActual(), expected) << "26.5 Table 26-1 (import q::*, import p::c): c on line 37 refers to p's c";

  // Sec 37.12 detail 4: only what a reference actually imported through an import is listed for it.
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr) << "module m not found";
  const hldb::PackageImport *const explicitImport = getImport(m, "p", "c");
  ASSERT_NE(explicitImport, nullptr) << "'import p::c;' not found";
  ASSERT_NE(explicitImport->getImportedItems(), nullptr) << "26.3: the reference to c imports p's c";
  ASSERT_EQ(explicitImport->getImportedItems()->size(), 1u);
  EXPECT_EQ(explicitImport->getImportedItems()->at(0), expected) << "26.3: 'import p::c;' imports p's c";
  const hldb::PackageImport *const wildcardImport = getImport(m, "q", "*");
  ASSERT_NE(wildcardImport, nullptr) << "'import q::*;' not found";
  EXPECT_TRUE((wildcardImport->getImportedItems() == nullptr) || wildcardImport->getImportedItems()->empty())
      << "26.3: nothing is imported through 'import q::*;'";
}

TEST_F(PkgExplicitAfterWildcardTest, NoErrors) {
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
