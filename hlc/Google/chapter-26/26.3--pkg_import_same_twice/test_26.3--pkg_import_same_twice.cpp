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

// IEEE 1800-2023 Sec 26.3: "Importing an identifier from the same package multiple times is allowed."
// Module m imports q::c twice (lines 28-29); c on line 30 binds to q's c.
// Source: tests/Google/chapter-26/26.3--pkg_import_same_twice.sv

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

class PkgImportSameTwiceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_import_same_twice.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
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
};

TEST_F(PkgImportSameTwiceTest, BothImportsAreRecorded) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr) << "module m not found";
  ASSERT_NE(m->getPackageImports(), nullptr);
  EXPECT_EQ(m->getPackageImports()->size(), 2u) << "two written 'import q::c;' declarations";
  EXPECT_NE(findImport(m->getPackageImports(), "q", "c"), nullptr);
}

TEST_F(PkgImportSameTwiceTest, CBindsToPackageC) {
  const hldb::Package *const pkg = getPkg("q");
  ASSERT_NE(pkg, nullptr);
  const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("c", pkg->getVariables());
  ASSERT_NE(expected, nullptr) << "q's c not found";
  const hldb::Module *const scope = getModule("m");
  ASSERT_NE(scope, nullptr) << "module m not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("y", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable y not found in m";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "y is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.3: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.3: the reference binds to q::c";
}

TEST_F(PkgImportSameTwiceTest, NoErrors) {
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
