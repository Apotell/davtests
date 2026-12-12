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

// IEEE 1800-2023 Sec 26.6: "By default, declarations imported into a package are not visible by way
// of subsequent imports of that package." p2 imports p1::x and uses it (line 30) but exports
// nothing. In m, p2's own q (line 35) is visible, while x (line 36) is undefined.
// Source: tests/Google/chapter-26/26.6--pkg_no_export_not_visible_err.sv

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

class PkgNoExportNotVisibleErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_no_export_not_visible_err.hlc"}); }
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

TEST_F(PkgNoExportNotVisibleErrTest, QBindsToP2Q) {
  const hldb::Variable *const expected = getPkgVar("p2", "q");
  ASSERT_NE(expected, nullptr) << "p2's q not found";
  const hldb::Module *const scope = getModule("m");
  ASSERT_NE(scope, nullptr) << "m not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("a", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable a not found in m";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "a is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.6: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.6: q is p2's own declaration";
}

TEST_F(PkgNoExportNotVisibleErrTest, ReportsXUndefined) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "x", 36, 11), nullptr)
      << "26.6: p2 does not export the x it imports";
}

TEST_F(PkgNoExportNotVisibleErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
