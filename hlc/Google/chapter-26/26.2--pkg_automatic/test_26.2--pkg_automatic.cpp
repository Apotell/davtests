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

// IEEE 1800-2023 Sec 26.2 (Syntax 26-1) allows a lifetime on a package declaration. Sec 6.21: the
// lifetime of a package applies to the functions declared in it without an explicit lifetime, and
// the default lifetime is static. So in "package automatic p" the function f and its local t are
// automatic, and in package q (no lifetime) the function g is static, as in "package static s",
// whose function h and its local u are static.
// Source: tests/Google/chapter-26/26.2--pkg_automatic.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgAutomaticTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_automatic.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(PkgAutomaticTest, AutomaticPackageMakesFunctionAutomatic) {
  const hldb::Package *const p = getPkg("p");
  ASSERT_NE(p, nullptr) << "package p not found";
  EXPECT_TRUE(p->getAutomatic()) << "'package automatic p'";
  const hldb::Function *const f = hldb::findByName<hldb::Function>("f", p->getTaskFuncs());
  ASSERT_NE(f, nullptr) << "function f not found";
  EXPECT_TRUE(f->getAutomatic()) << "6.21: f inherits the automatic lifetime of package p";
  const hldb::Variable *const t = hldb::findByName<hldb::Variable>("t", f->getVariables());
  ASSERT_NE(t, nullptr) << "local variable t of f not found";
  EXPECT_TRUE(t->getAutomatic()) << "6.21: the local t of the automatic function f is automatic";
}

TEST_F(PkgAutomaticTest, StaticPackageFunctionIsStatic) {
  const hldb::Package *const q = getPkg("q");
  ASSERT_NE(q, nullptr) << "package q not found";
  EXPECT_FALSE(q->getAutomatic()) << "a package without a lifetime is static";
  const hldb::Function *const g = hldb::findByName<hldb::Function>("g", q->getTaskFuncs());
  ASSERT_NE(g, nullptr) << "function g not found";
  EXPECT_FALSE(g->getAutomatic()) << "6.21: g is static";
}

TEST_F(PkgAutomaticTest, ExplicitlyStaticPackageFunctionIsStatic) {
  const hldb::Package *const s = getPkg("s");
  ASSERT_NE(s, nullptr) << "package static s not found";
  EXPECT_FALSE(s->getAutomatic()) << "'package static s'";
  EXPECT_EQ(s->getStartLine(), 37u);
  const hldb::Function *const h = hldb::findByName<hldb::Function>("h", s->getTaskFuncs());
  ASSERT_NE(h, nullptr) << "function h not found";
  EXPECT_FALSE(h->getAutomatic()) << "6.21: h inherits the static lifetime of package s";
  const hldb::Variable *const u = hldb::findByName<hldb::Variable>("u", h->getVariables());
  ASSERT_NE(u, nullptr) << "local variable u of h not found";
  EXPECT_FALSE(u->getAutomatic()) << "6.21: the local u of the static function h is static";
}

TEST_F(PkgAutomaticTest, NoErrors) {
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
