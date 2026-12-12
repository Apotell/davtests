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

// IEEE 1800-2023 Sec 26.3: "An explicit import only imports the symbols specifically referenced by the
// import." Module top imports p::x (line 30), so x on line 31 binds to p's x, while y on line 32 is
// not visible: "For a reference to an identifier other than function or task call, it shall be
// illegal if no identifier can be found that matches the reference."
// Source: tests/Google/chapter-26/26.3--pkg_explicit_import_only_named_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

namespace hlc {

class PkgExplicitImportOnlyNamedErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_explicit_import_only_named_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // True if an error-or-worse event (syntax and fatal included) has an argument on 'line'.
  static bool hasErrorOnLine(uint32_t line) {
    for (const hldb::Event &e : m_session->getEventListener()->getEvents()) {
      const hldb::EventDefinition *const def = e.getDefinition();
      if ((def == nullptr) || (def->m_severity > hldb::EventSeverity::Error)) continue;
      for (const hldb::EventArg &arg : e.getArguments()) {
        if (arg.m_line == line) return true;
      }
    }
    return false;
  }
};

TEST_F(PkgExplicitImportOnlyNamedErrTest, ExplicitlyImportedXBindsToPackageX) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("x", pkg->getVariables());
  ASSERT_NE(expected, nullptr) << "p's x not found";
  const hldb::Module *const scope = getModule("top");
  ASSERT_NE(scope, nullptr) << "module top not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("a", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable a not found in top";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "a is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.3: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.3: the reference binds to p::x";
}

TEST_F(PkgExplicitImportOnlyNamedErrTest, ReportsErrorOnLine32) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(32)) << "26.3: y is not imported by 'import p::x;'";
}

TEST_F(PkgExplicitImportOnlyNamedErrTest, CompilerReportsAnError) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

// IEEE 1800-2023 Sec 26.3: an explicit import makes only the named item visible, so y is not
// visible in "int b = y;".
TEST_F(PkgExplicitImportOnlyNamedErrTest, NameNotImportedIsReported) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "y", 32, 11), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
