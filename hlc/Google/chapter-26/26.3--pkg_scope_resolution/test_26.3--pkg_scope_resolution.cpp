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

// IEEE 1800-2023 Sec 26.3: "One way to use declarations made in a package is to reference them using
// the package scope resolution operator ::", e.g. "ComplexPkg::Complex cout = ComplexPkg::mul(a, b);"
// (line 36). Module top imports nothing: the type of a, b and cout is ComplexPkg's Complex, and the
// call binds to ComplexPkg's mul with top's a and b as its arguments.
// Sec 26.2: declarations of a package "may be referenced within modules, interfaces, programs,
// checkers, and other packages by either import or fully resolved name." Package q reaches p by an
// explicit import and by fully resolved names (p::T, p::f). Checker uck reaches p by a wildcard import
// (Sec 26.3) and by a fully resolved call. Module m reaches a sequence, a property and a checker of p
// through explicit imports.
// Source: tests/Google/chapter-26/26.3--pkg_scope_resolution.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/checker_decl.h>
#include <hldb/checker_typespec.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/package.h>
#include <hldb/package_import.h>
#include <hldb/parameter.h>
#include <hldb/property_decl.h>
#include <hldb/property_inst.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sequence_decl.h>
#include <hldb/sequence_inst.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>
#include <vector>

namespace hlc {

class PkgScopeResolutionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_scope_resolution.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Collects the property and sequence instances of the design.
  class AssertionInstanceCollector : public hldb::Visitor {
   public:
    std::vector<const hldb::Any *> m_objects;

   protected:
    void visitPropertyInst(const hldb::PropertyInst *object) override { m_objects.emplace_back(object); }
    void visitSequenceInst(const hldb::SequenceInst *object) override { m_objects.emplace_back(object); }
  };

  // The checker declared in the compilation unit with this name, or nullptr.
  static const hldb::CheckerDecl *getUnitChecker(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::CheckerDecl *const ck = hldb::findByName<hldb::CheckerDecl>(name, unit->getCheckerDecls())) {
        return ck;
      }
    }
    return nullptr;
  }

  // The instance of class T inside 'scope' that names 'name' as written, or nullptr.
  template <typename T>
  static const T *findInstance(const hldb::Any *scope, std::string_view name) {
    AssertionInstanceCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      const T *const t = any_cast<T>(object);
      if ((t == nullptr) || !hldb::isAncestor(object, scope)) continue;
      if (t->getName() == name) return t;
    }
    return nullptr;
  }

  // The first import of package 'name' importing 'item' (an identifier or "*") in 'imports', or nullptr.
  static const hldb::PackageImport *findImport(const hldb::PackageImportCollection *imports, std::string_view name,
                                               std::string_view item) {
    if (imports == nullptr) return nullptr;
    for (const hldb::PackageImport *const import : *imports) {
      if ((import->getName() == name) && (import->getItem() == item)) return import;
    }
    return nullptr;
  }

  static bool hasImported(const hldb::PackageImport *import, const hldb::Any *declaration) {
    const hldb::AnyCollection *const items = import->getImportedItems();
    return (items != nullptr) && (std::find(items->cbegin(), items->cend(), declaration) != items->cend());
  }

  static const hldb::TypedefTypespec *getT() {
    const hldb::Package *const p = getPkg("p");
    return (p != nullptr) ? hldb::findByName<hldb::TypedefTypespec>("T", p->getTypespecs()) : nullptr;
  }

  static const hldb::Parameter *getW() {
    const hldb::Package *const p = getPkg("p");
    return (p != nullptr) ? hldb::findByName<hldb::Parameter>("W", p->getParameters()) : nullptr;
  }

  static const hldb::Function *getF() {
    const hldb::Package *const p = getPkg("p");
    return (p != nullptr) ? hldb::findByName<hldb::Function>("f", p->getTaskFuncs()) : nullptr;
  }

  // Checks that the initializer of 'variable' is the call p::f(W) bound to p's f, with W bound to p's W.
  static void checkCallOfPf(const hldb::Variable *variable) {
    ASSERT_NE(variable, nullptr);
    const hldb::FuncCall *const call = variable->getExpr<hldb::FuncCall>();
    ASSERT_NE(call, nullptr) << "p::f(W)";
    ASSERT_NE(getF(), nullptr);
    EXPECT_EQ(call->getTaskFunc(), getF());
    const hldb::RefObj *const qualifier = call->getNameQualifier<hldb::RefObj>();
    ASSERT_NE(qualifier, nullptr) << "the package scope p::";
    EXPECT_EQ(qualifier->getActual(), getPkg("p"));
    ASSERT_NE(call->getArguments(), nullptr);
    ASSERT_EQ(call->getArguments()->size(), 1u);
    const hldb::RefObj *const w = any_cast<hldb::RefObj>(call->getArguments()->at(0)->getHighConn());
    ASSERT_NE(w, nullptr) << "argument W";
    ASSERT_NE(getW(), nullptr);
    EXPECT_EQ(w->getActual(), getW());
  }
};

TEST_F(PkgScopeResolutionTest, QualifiedTypeResolvesToPackageTypedef) {
  const hldb::Package *const pkg = getPkg("ComplexPkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Typedef *const expected = hldb::findByName<hldb::Typedef>("Complex", pkg->getTypedefs());
  ASSERT_NE(expected, nullptr) << "typedef Complex not found in ComplexPkg";
  const hldb::Module *const scope = getModule("top");
  ASSERT_NE(scope, nullptr) << "module top not found";
  for (std::string_view name : {"a", "b", "cout"}) {
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(name, scope->getVariables());
    ASSERT_NE(v, nullptr) << "variable " << name << " not found";
    ASSERT_NE(v->getTypespec(), nullptr) << "variable " << name << " has a type";
    const hldb::TypedefTypespec *const tts = v->getTypespec()->getActual<hldb::TypedefTypespec>();
    ASSERT_NE(tts, nullptr) << "26.3: the type of " << name << " resolves to a typedef";
    EXPECT_EQ(tts->getTypedef(), expected) << "26.3: " << name << " is of type ComplexPkg::Complex";
  }
}

TEST_F(PkgScopeResolutionTest, QualifiedCallBindsToPackageFunction) {
  const hldb::Package *const pkg = getPkg("ComplexPkg");
  ASSERT_NE(pkg, nullptr);
  const hldb::Function *const mul = hldb::findByName<hldb::Function>("mul", pkg->getTaskFuncs());
  ASSERT_NE(mul, nullptr) << "function mul not found";
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const cout = hldb::findByName<hldb::Variable>("cout", top->getVariables());
  ASSERT_NE(cout, nullptr) << "variable cout not found";
  const hldb::FuncCall *const call = cout->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "cout is initialized with a function call";
  EXPECT_EQ(call->getTaskFunc(), mul) << "26.3: ComplexPkg::mul(a, b) binds to ComplexPkg's mul";
}

TEST_F(PkgScopeResolutionTest, CallArgumentsAreModuleVariables) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const cout = hldb::findByName<hldb::Variable>("cout", top->getVariables());
  ASSERT_NE(cout, nullptr);
  const hldb::FuncCall *const call = cout->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 2u);
  const char *const names[] = {"a", "b"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::Variable *const expected = hldb::findByName<hldb::Variable>(names[i], top->getVariables());
    ASSERT_NE(expected, nullptr) << "variable " << names[i] << " not found";
    const hldb::NamedArgument *const arg = call->getArguments()->at(i);
    const hldb::RefObj *const ref = arg->getHighConn<hldb::RefObj>();
    ASSERT_NE(ref, nullptr) << "argument " << i << " is a reference";
    EXPECT_EQ(ref->getActual(), expected) << "argument " << i << " is top's " << names[i];
  }
}

TEST_F(PkgScopeResolutionTest, NoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Sec 26.3: "import p::W;" in package q imports p's parameter W.
TEST_F(PkgScopeResolutionTest, PackageExplicitImportOfParameter) {
  const hldb::Package *const q = getPkg("q");
  ASSERT_NE(q, nullptr);
  const hldb::PackageImport *const import = findImport(q->getPackageImports(), "p", "W");
  ASSERT_NE(import, nullptr) << "import p::W in q";
  ASSERT_NE(getW(), nullptr);
  EXPECT_TRUE(hasImported(import, getW()));
}

// Sec 26.3: the fully resolved type name p::T in package q denotes p's typedef T.
TEST_F(PkgScopeResolutionTest, PackageQualifiedTypeBindsToP) {
  const hldb::Package *const q = getPkg("q");
  ASSERT_NE(q, nullptr);
  const hldb::Variable *const qv = hldb::findByName<hldb::Variable>("qv", q->getVariables());
  ASSERT_NE(qv, nullptr);
  ASSERT_NE(qv->getTypespec(), nullptr);
  ASSERT_NE(getT(), nullptr);
  EXPECT_EQ(qv->getTypespec()->getActual(), getT());
}

// Sec 26.3: p::f(W) in package q calls p's f; W is p's W, imported explicitly.
TEST_F(PkgScopeResolutionTest, PackageQualifiedCallBindsToP) {
  const hldb::Package *const q = getPkg("q");
  ASSERT_NE(q, nullptr);
  checkCallOfPf(hldb::findByName<hldb::Variable>("qi", q->getVariables()));
}

// Sec 26.3: "import p::*;" in checker uck; the reference to T imports p's typedef T into the checker.
TEST_F(PkgScopeResolutionTest, CheckerWildcardImportOfType) {
  const hldb::CheckerDecl *const uck = getUnitChecker("uck");
  ASSERT_NE(uck, nullptr);
  const hldb::Variable *const cv = hldb::findByName<hldb::Variable>("cv", uck->getVariables());
  ASSERT_NE(cv, nullptr);
  ASSERT_NE(cv->getTypespec(), nullptr);
  ASSERT_NE(getT(), nullptr);
  EXPECT_EQ(cv->getTypespec()->getActual(), getT());
  const hldb::PackageImport *const import = findImport(uck->getPackageImports(), "p", "*");
  ASSERT_NE(import, nullptr) << "import p::* in uck";
  EXPECT_TRUE(hasImported(import, getT()));
}

// Sec 26.3, 17.7.1: the checker variable ci is initialized by the call p::f(W).
TEST_F(PkgScopeResolutionTest, CheckerQualifiedCallBindsToP) {
  const hldb::CheckerDecl *const uck = getUnitChecker("uck");
  ASSERT_NE(uck, nullptr);
  checkCallOfPf(hldb::findByName<hldb::Variable>("ci", uck->getVariables()));
}

// Sec 26.3: sq in the assertion of checker uck is p's sequence, found through the wildcard import.
TEST_F(PkgScopeResolutionTest, CheckerSequenceThroughWildcardImport) {
  const hldb::Package *const p = getPkg("p");
  const hldb::CheckerDecl *const uck = getUnitChecker("uck");
  ASSERT_NE(p, nullptr);
  ASSERT_NE(uck, nullptr);
  const hldb::SequenceDecl *const decl = hldb::findByName<hldb::SequenceDecl>("sq", p->getSequenceDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::SequenceInst *const sq = findInstance<hldb::SequenceInst>(uck, "sq");
  ASSERT_NE(sq, nullptr) << "sq(a) in uck";
  EXPECT_EQ(sq->getSequenceDecl(), decl);
  const hldb::PackageImport *const import = findImport(uck->getPackageImports(), "p", "*");
  ASSERT_NE(import, nullptr) << "import p::* in uck";
  EXPECT_TRUE(hasImported(import, decl));
}

// Sec 26.2, 26.3: "import p::sq;" in m; sq in m's assertion is p's sequence.
TEST_F(PkgScopeResolutionTest, ModuleExplicitImportOfSequence) {
  const hldb::Package *const p = getPkg("p");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::SequenceDecl *const decl = hldb::findByName<hldb::SequenceDecl>("sq", p->getSequenceDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::SequenceInst *const sq = findInstance<hldb::SequenceInst>(m, "sq");
  ASSERT_NE(sq, nullptr) << "sq(a) in m";
  EXPECT_EQ(sq->getSequenceDecl(), decl);
  const hldb::PackageImport *const import = findImport(m->getPackageImports(), "p", "sq");
  ASSERT_NE(import, nullptr) << "import p::sq in m";
  EXPECT_TRUE(hasImported(import, decl));
}

// Sec 26.2, 26.3: "import p::pr;" in m; pr in m's assertion is p's property.
TEST_F(PkgScopeResolutionTest, ModuleExplicitImportOfProperty) {
  const hldb::Package *const p = getPkg("p");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::PropertyDecl *const decl = hldb::findByName<hldb::PropertyDecl>("pr", p->getPropertyDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::PropertyInst *const pr = findInstance<hldb::PropertyInst>(m, "pr");
  ASSERT_NE(pr, nullptr) << "pr(a) in m";
  EXPECT_EQ(pr->getPropertyDecl(), decl);
  const hldb::PackageImport *const import = findImport(m->getPackageImports(), "p", "pr");
  ASSERT_NE(import, nullptr) << "import p::pr in m";
  EXPECT_TRUE(hasImported(import, decl));
}

// Sec 26.2, 26.3, 17.3: "import p::ck;" in m; "ck c(a, clk);" is an instance of p's checker ck.
TEST_F(PkgScopeResolutionTest, ModuleExplicitImportOfChecker) {
  const hldb::Package *const p = getPkg("p");
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("m", m_design->getAllModules());
  ASSERT_NE(p, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::CheckerDecl *const decl = hldb::findByName<hldb::CheckerDecl>("ck", p->getCheckerDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::RefInstance *const c = hldb::findByName<hldb::RefInstance>("c", m->getRefInstances());
  ASSERT_NE(c, nullptr) << "ck c(a, clk) in m";
  ASSERT_NE(c->getTypespec(), nullptr);
  const hldb::CheckerTypespec *const ts = any_cast<hldb::CheckerTypespec>(c->getTypespec()->getActual());
  ASSERT_NE(ts, nullptr) << "the instantiated type is a checker";
  EXPECT_EQ(ts->getCheckerDecl(), decl);
  const hldb::PackageImport *const import = findImport(m->getPackageImports(), "p", "ck");
  ASSERT_NE(import, nullptr) << "import p::ck in m";
  EXPECT_TRUE(hasImported(import, decl));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
