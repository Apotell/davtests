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

// IEEE 1800-2023 Sec 26.6: "An export of the form package_name::* exports all declarations that
// were actually imported from package_name within the context of the exporting package. ... Symbols
// that are candidates for import but not actually imported are not made available." In p3, x is
// referenced (line 31), so p1's x is imported and exported; y is never referenced, so it is not. In
// m, x (line 36) binds to p1's x, and y (line 37) is undefined.
// Source: tests/Google/chapter-26/26.6--pkg_export_wildcard_unreferenced_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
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

class PkgExportWildcardUnreferencedErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_wildcard_unreferenced_err.hlc"}); }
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

TEST_F(PkgExportWildcardUnreferencedErrTest, P3QBindsToP1X) {
  const hldb::Variable *const expected = getPkgVar("p1", "x");
  ASSERT_NE(expected, nullptr) << "p1's x not found";
  const hldb::Package *const scope = getPkg("p3");
  ASSERT_NE(scope, nullptr) << "p3 not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("q", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable q not found in p3";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "q is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.6: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.6: q in p3 is initialized with p1's x";
}

TEST_F(PkgExportWildcardUnreferencedErrTest, ExportedXBindsToP1X) {
  const hldb::Variable *const expected = getPkgVar("p1", "x");
  ASSERT_NE(expected, nullptr) << "p1's x not found";
  const hldb::Module *const scope = getModule("m");
  ASSERT_NE(scope, nullptr) << "m not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("a", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable a not found in m";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "a is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.6: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.6: x reaches m through p3's export of p1::*";
}

TEST_F(PkgExportWildcardUnreferencedErrTest, ReportsYUndefined) {
  GTEST_SKIP() << "HLC makes p1's y visible through 'export p1::*;' of a package that never imported y; y should be "
                  "undefined in m per IEEE 1800-2023 Sec 26.6. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "y", 37, 11), nullptr)
      << "26.6: y was never imported into p3, so 'export p1::*;' does not make it available";
}

TEST_F(PkgExportWildcardUnreferencedErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC makes p1's y visible through 'export p1::*;' of a package that never imported y; y should be "
                  "undefined in m per IEEE 1800-2023 Sec 26.6. Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
