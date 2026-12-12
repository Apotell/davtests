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

// IEEE 1800-2023 Sec 26.6, A.1.11: a package_export_declaration is a package_item only. The
// compilation-unit scope is not a package, so "export p1::x;" (line 29) and "export *::*;" (line 30)
// are errors. The import on line 28 is legal there (Sec 26.3), and makes x visible in m (line 33).
// Source: tests/Google/chapter-26/26.6--pkg_export_in_unit_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgExportInUnitErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_export_in_unit_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(PkgExportInUnitErrTest, ReportsExplicitExport) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::CompPackageExportOutsidePackage, "p1::x", 29, 8), nullptr)
      << "26.6: only a package can export";
}

TEST_F(PkgExportInUnitErrTest, ReportsWildcardExport) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_NE(findEvent(EventType::CompPackageExportOutsidePackage, "*::*", 30, 1), nullptr)
      << "26.6: only a package can export";
}

TEST_F(PkgExportInUnitErrTest, ImportInUnitIsVisible) {
  const hldb::Package *const p1 = hldb::findByName<hldb::Package>("p1", m_design->getAllPackages());
  ASSERT_NE(p1, nullptr);
  const hldb::Variable *const x = hldb::findByName<hldb::Variable>("x", p1->getVariables());
  ASSERT_NE(x, nullptr);
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const a = hldb::findByName<hldb::Variable>("a", m->getVariables());
  ASSERT_NE(a, nullptr);
  const hldb::RefObj *const ref = a->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getActual(), x) << "26.3: import p1::* in the compilation unit makes x visible";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
