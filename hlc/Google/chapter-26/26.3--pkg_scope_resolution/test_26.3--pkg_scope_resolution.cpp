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

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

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
