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
// import ComplexPkg::Complex; import ComplexPkg::add;" (lines 37-38). After them, Complex and add are
// used without a package qualifier (lines 40-41) and refer to ComplexPkg's declarations.
// ComplexPkg also declares a type parameter, Scalar (line 28; a local parameter there, Sec 6.20.1),
// which is one of its types and is imported like any other: explicitly by top (line 39, used on line
// 42), and through a wildcard import by top2, where $bits(Scalar) names it (line 47).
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
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>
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
  EXPECT_EQ(top->getPackageImports()->size(), 3u);
  EXPECT_NE(findImport(top->getPackageImports(), "ComplexPkg", "Complex"), nullptr) << "import ComplexPkg::Complex;";
  EXPECT_NE(findImport(top->getPackageImports(), "ComplexPkg", "add"), nullptr) << "import ComplexPkg::add;";
  EXPECT_NE(findImport(top->getPackageImports(), "ComplexPkg", "Scalar"), nullptr) << "import ComplexPkg::Scalar;";

  // Sec 26.3, 37.12 detail 4: each explicit import imports the declaration it names, once referenced.
  const hldb::Package *const pkg = getPkg("ComplexPkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Function *const add = hldb::findByName<hldb::Function>("add", pkg->getTaskFuncs());
  ASSERT_NE(add, nullptr) << "function add not found";
  const hldb::TypeParameter *const scalar = hldb::findByName<hldb::TypeParameter>("Scalar", pkg->getParameters());
  ASSERT_NE(scalar, nullptr) << "type parameter Scalar not found in ComplexPkg";

  const hldb::PackageImport *const complexImport = findImport(top->getPackageImports(), "ComplexPkg", "Complex");
  ASSERT_NE(complexImport, nullptr);
  ASSERT_NE(complexImport->getImportedItems(), nullptr) << "26.3: Complex (lines 40-41) is imported";
  ASSERT_EQ(complexImport->getImportedItems()->size(), 1u);
  EXPECT_EQ(complexImport->getImportedItems()->at(0)->getName(), std::string_view("Complex"));

  const hldb::PackageImport *const addImport = findImport(top->getPackageImports(), "ComplexPkg", "add");
  ASSERT_NE(addImport, nullptr);
  ASSERT_NE(addImport->getImportedItems(), nullptr) << "26.3: add (line 41) is imported";
  ASSERT_EQ(addImport->getImportedItems()->size(), 1u);
  EXPECT_EQ(addImport->getImportedItems()->at(0), add);

  const hldb::PackageImport *const scalarImport = findImport(top->getPackageImports(), "ComplexPkg", "Scalar");
  ASSERT_NE(scalarImport, nullptr);
  ASSERT_NE(scalarImport->getImportedItems(), nullptr) << "26.3: Scalar (line 42) is imported";
  ASSERT_EQ(scalarImport->getImportedItems()->size(), 1u);
  EXPECT_EQ(scalarImport->getImportedItems()->at(0), scalar) << "26.3: the import names the type parameter";

  // Sec 6.20.3: a type parameter names a type; m's type is ComplexPkg's Scalar.
  const hldb::Variable *const m = hldb::findByName<hldb::Variable>("m", top->getVariables());
  ASSERT_NE(m, nullptr) << "variable m not found";
  ASSERT_NE(m->getTypespec(), nullptr) << "variable m has a type";
  EXPECT_EQ(m->getTypespec()->getActual(), scalar) << "26.3: Scalar on line 42 is ComplexPkg's type parameter";

  // Sec 26.3: in top2, $bits(Scalar) (line 47) names Scalar, which it imports through 'import
  // ComplexPkg::*;', and nothing else of ComplexPkg.
  const hldb::Module *const top2 = getModule("top2");
  ASSERT_NE(top2, nullptr) << "module top2 not found";
  const hldb::PackageImport *const wildcardImport = findImport(top2->getPackageImports(), "ComplexPkg", "*");
  ASSERT_NE(wildcardImport, nullptr) << "import ComplexPkg::*;";
  ASSERT_NE(wildcardImport->getImportedItems(), nullptr) << "26.3: $bits(Scalar) imports Scalar";
  ASSERT_EQ(wildcardImport->getImportedItems()->size(), 1u);
  EXPECT_EQ(wildcardImport->getImportedItems()->at(0), scalar) << "26.3: top2 imports ComplexPkg's Scalar";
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
