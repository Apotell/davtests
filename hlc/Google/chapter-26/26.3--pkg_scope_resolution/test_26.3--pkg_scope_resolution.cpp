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
// Source: tests/Google/chapter-26/26.3--pkg_scope_resolution.sv
//
// Suite PkgQualifiedAssertionItemsTest, compiling 26.2--pkg_qualified_assertion_items.hlc:
// IEEE 1800-2023 Sec 26.2: sequences, properties and checkers declared in a package "may be referenced
// ... by either import or fully resolved name." Annex A.9.3: ps_or_hierarchical_property_identifier and
// ps_or_hierarchical_sequence_identifier take an optional package_scope, and so does
// ps_checker_identifier in checker_instantiation (A.4.1.4). Module m references p's property, sequence
// and checker as p::pr, p::sq and p::ck.
// Source: tests/Google/chapter-26/26.2--pkg_qualified_assertion_items.sv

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

// Collects the property and sequence instances of the design.
class QualifiedInstanceCollector : public hldb::Visitor {
 public:
  std::vector<const hldb::Any *> m_objects;

 protected:
  void visitPropertyInst(const hldb::PropertyInst *object) override { m_objects.emplace_back(object); }
  void visitSequenceInst(const hldb::SequenceInst *object) override { m_objects.emplace_back(object); }
};

class PkgQualifiedAssertionItemsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_qualified_assertion_items.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getP() { return hldb::findByName<hldb::Package>("p", m_design->getAllPackages()); }

  static const hldb::Module *getM() { return hldb::findByDefName<hldb::Module>("m", m_design->getAllModules()); }

  // The instance of class T inside 'scope' that names 'name', or nullptr.
  template <typename T>
  static const T *findInstance(const hldb::Any *scope, std::string_view name) {
    QualifiedInstanceCollector collector;
    collector.visit(m_design);
    for (const hldb::Any *const object : collector.m_objects) {
      const T *const t = any_cast<T>(object);
      if ((t == nullptr) || !hldb::isAncestor(object, scope)) continue;
      if (t->getName() == name) return t;
    }
    return nullptr;
  }
};

TEST_F(PkgQualifiedAssertionItemsTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "Sec 26.2, A.9.3: HLC reports a syntax error for the checker instantiation 'p::ck c(a, clk);' and "
                  "reports 'p::pr' and 'p::sq' as undefined properties.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0);
}

// Sec 26.2, A.9.3: p::pr(a) is an instance of p's property pr.
TEST_F(PkgQualifiedAssertionItemsTest, QualifiedPropertyBindsToP) {
  GTEST_SKIP() << "Sec 26.2, A.9.3: HLC does not resolve the package-qualified property instance 'p::pr(a)' to "
                  "the property declared in package p.";
  const hldb::Package *const p = getP();
  const hldb::Module *const m = getM();
  ASSERT_NE(p, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::PropertyDecl *const decl = hldb::findByName<hldb::PropertyDecl>("pr", p->getPropertyDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::PropertyInst *const pr = findInstance<hldb::PropertyInst>(m, "pr");
  ASSERT_NE(pr, nullptr) << "p::pr(a) in m";
  EXPECT_EQ(pr->getPropertyDecl(), decl);
}

// Sec 26.2, A.9.3: p::sq(a) is an instance of p's sequence sq.
TEST_F(PkgQualifiedAssertionItemsTest, QualifiedSequenceBindsToP) {
  GTEST_SKIP() << "Sec 26.2, A.9.3: HLC does not resolve the package-qualified sequence instance 'p::sq(a)' to "
                  "the sequence declared in package p.";
  const hldb::Package *const p = getP();
  const hldb::Module *const m = getM();
  ASSERT_NE(p, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::SequenceDecl *const decl = hldb::findByName<hldb::SequenceDecl>("sq", p->getSequenceDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::SequenceInst *const sq = findInstance<hldb::SequenceInst>(m, "sq");
  ASSERT_NE(sq, nullptr) << "p::sq(a) in m";
  EXPECT_EQ(sq->getSequenceDecl(), decl);
}

// Sec 26.2, A.4.1.4, 17.3: "p::ck c(a, clk);" is an instance of p's checker ck.
TEST_F(PkgQualifiedAssertionItemsTest, QualifiedCheckerInstance) {
  GTEST_SKIP() << "Sec 26.2, A.4.1.4: HLC reports a syntax error for a checker instantiation whose checker name "
                  "carries a package scope ('p::ck c(a, clk);').";
  const hldb::Package *const p = getP();
  const hldb::Module *const m = getM();
  ASSERT_NE(p, nullptr);
  ASSERT_NE(m, nullptr);
  const hldb::CheckerDecl *const decl = hldb::findByName<hldb::CheckerDecl>("ck", p->getCheckerDecls());
  ASSERT_NE(decl, nullptr);
  const hldb::RefInstance *const c = hldb::findByName<hldb::RefInstance>("c", m->getRefInstances());
  ASSERT_NE(c, nullptr) << "p::ck c(a, clk) in m";
  ASSERT_NE(c->getTypespec(), nullptr);
  const hldb::CheckerTypespec *const ts = any_cast<hldb::CheckerTypespec>(c->getTypespec()->getActual());
  ASSERT_NE(ts, nullptr) << "the instantiated type is a checker";
  EXPECT_EQ(ts->getCheckerDecl(), decl);
}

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

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
