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

// IEEE 1800-2023 Sec 26.3: "Explicit import allows control over precisely which symbols are imported:
// import ComplexPkg::Complex; import ComplexPkg::add;" (lines 35-36). After them, Complex and add are
// used without a package qualifier (lines 37-38) and refer to ComplexPkg's declarations.
// Source: tests/Google/chapter-26/26.3--pkg_explicit_import.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgExplicitImportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_explicit_import.hlc"}); }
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

TEST_F(PkgExplicitImportTest, ImportsAreRecorded) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr) << "module top not found";
  ASSERT_NE(top->getPackageImports(), nullptr);
  EXPECT_EQ(top->getPackageImports()->size(), 2u);
  EXPECT_NE(findImport(top->getPackageImports(), "ComplexPkg", "Complex"), nullptr) << "import ComplexPkg::Complex;";
  EXPECT_NE(findImport(top->getPackageImports(), "ComplexPkg", "add"), nullptr) << "import ComplexPkg::add;";
}

TEST_F(PkgExplicitImportTest, ImportedTypeResolvesToPackageTypedef) {
  const hldb::Package *const pkg = getPkg("ComplexPkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Typedef *const expected = hldb::findByName<hldb::Typedef>("Complex", pkg->getTypedefs());
  ASSERT_NE(expected, nullptr) << "typedef Complex not found in ComplexPkg";
  const hldb::Module *const scope = getModule("top");
  ASSERT_NE(scope, nullptr) << "module top not found";
  for (std::string_view name : {"a", "b", "s"}) {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, scope->getVariables());
    ASSERT_NE(v, nullptr) << "variable " << name << " not found";
    ASSERT_NE(v->getTypespec(), nullptr) << "variable " << name << " has a type";
    const hldb::TypedefTypespec *const tts = v->getTypespec()->getActual<hldb::TypedefTypespec>();
    ASSERT_NE(tts, nullptr) << "26.3: the type of " << name << " resolves to a typedef";
    EXPECT_EQ(tts->getTypedef(), expected) << "26.3: " << name << " is of type ComplexPkg::Complex";
  }
}

TEST_F(PkgExplicitImportTest, ImportedFunctionCallBindsToPackageFunction) {
  const hldb::Package *const pkg = getPkg("ComplexPkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Function *const add = hldb::findByName<hldb::Function>("add", pkg->getTaskFuncs());
  ASSERT_NE(add, nullptr) << "function add not found";
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const s = hldb::findByName<hldb::Variable>("s", top->getVariables());
  ASSERT_NE(s, nullptr) << "variable s not found";
  const hldb::FuncCall *const call = s->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "s is initialized with a function call";
  EXPECT_EQ(call->getTaskFunc(), add) << "26.3: add(a, b) binds to ComplexPkg's add";
}

TEST_F(PkgExplicitImportTest, NoErrors) {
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
