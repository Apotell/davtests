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

// IEEE 1800-2023 Sec 26.3: a reference that finds a name through a wildcard import imports it. Module m
// references byte_t through "import p::*", so the import imported byte_t. Sec 23.10: "m #(.W(2)) u();"
// overrides W, and the module it instantiates is a specialization of m; the override changes no name
// m's body resolves, so the specialization's "import p::*" imported byte_t as well.
// Source: tests/Google/chapter-26/26.3--pkg_import_in_specialization.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>

namespace hlc {

class PkgImportInSpecializationTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_import_in_specialization.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // byte_t as package p declares it.
  static const hldb::TypedefTypespec *getByteT() {
    const hldb::Package *const p = hldb::findByName<hldb::Package>("p", m_design->getAllPackages());
    return (p != nullptr) ? hldb::findByName<hldb::TypedefTypespec>("byte_t", p->getTypespecs()) : nullptr;
  }

  // The module instance u of top instantiates.
  static const hldb::Module *getInstantiated() {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    if (top == nullptr) return nullptr;
    const hldb::RefInstance *const u = hldb::findByName<hldb::RefInstance>("u", top->getRefInstances());
    if ((u == nullptr) || (u->getTypespec() == nullptr)) return nullptr;
    const hldb::ModuleTypespec *const ts = any_cast<hldb::ModuleTypespec>(u->getTypespec()->getActual());
    return (ts != nullptr) ? ts->getModule() : nullptr;
  }

  // Checks that module 'm' has the wildcard import of p, that the import imported byte_t, and that m's
  // variable b is of that type.
  static void checkImportsByteT(const hldb::Module *m) {
    const hldb::TypedefTypespec *const byteT = getByteT();
    ASSERT_NE(byteT, nullptr) << "p declares byte_t";
    const hldb::PackageImport *const import = hldb::findByName<hldb::PackageImport>("p", m->getPackageImports());
    ASSERT_NE(import, nullptr) << "26.3: import p::*";
    EXPECT_EQ(import->getItem(), std::string_view("*"));
    const hldb::AnyCollection *const items = import->getImportedItems();
    ASSERT_NE(items, nullptr);
    EXPECT_NE(std::find(items->cbegin(), items->cend(), byteT), items->cend())
        << "26.3: b references byte_t through the import";
    const hldb::Variable *const b = hldb::findByName<hldb::Variable>("b", m->getVariables());
    ASSERT_NE(b, nullptr);
    ASSERT_NE(b->getTypespec(), nullptr);
    EXPECT_EQ(b->getTypespec()->getActual(), byteT) << "26.3: b is of p's byte_t";
  }
};

TEST_F(PkgImportInSpecializationTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0);
}

TEST_F(PkgImportInSpecializationTest, DefinitionImportsByteT) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  checkImportsByteT(m);
}

TEST_F(PkgImportInSpecializationTest, SpecializationImportsByteT) {
  const hldb::Module *const spec = getInstantiated();
  ASSERT_NE(spec, nullptr) << "23.10: u instantiates m with W overridden";
  EXPECT_EQ(hldb::getDefName(spec), std::string_view("m"));
  EXPECT_TRUE(spec->getIsSpecialization()) << "23.10: W = 2 is not m's default";
  EXPECT_EQ(spec->getSpecializedFrom(), hldb::findByDefName<hldb::Module>("m", m_design->getAllModules()));
  checkImportsByteT(spec);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
