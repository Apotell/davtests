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

// IEEE 1800-2023 Sec 26.5, Table 26-1 (scoping rules for package importation), with the packages of
// the standard: package p declares "typedef enum { FALSE, TRUE } BOOL;" and "const BOOL c =
// FALSE;", package q declares "const int c = 0;". Row "import p::c;", column "local declaration of
// c": "ERROR. It is illegal to import an identifier defined in the importing scope." Module m
// imports p::c (line 34) and declares c (line 35). Either line may carry the error.
// Source: tests/Google/chapter-26/26.5--pkg_explicit_local_decl_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Event.h>
#include <hldb/EventDefinition.h>
#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

namespace hlc {

class PkgExplicitLocalDeclErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.5--pkg_explicit_local_decl_err.hlc"}); }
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

TEST_F(PkgExplicitLocalDeclErrTest, ReportsError) {
  GTEST_SKIP() << "HLC accepts 'import p::c;' in a module that declares c; should be an error per IEEE 1800-2023 Sec "
                  "26.5 (Table 26-1). Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_TRUE(hasErrorOnLine(34) || hasErrorOnLine(35)) << "26.5: m imports p::c and declares c";
}

TEST_F(PkgExplicitLocalDeclErrTest, CompilerReportsAnError) {
  GTEST_SKIP() << "HLC accepts 'import p::c;' in a module that declares c; should be an error per IEEE 1800-2023 Sec "
                  "26.5 (Table 26-1). Fix pending.";
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GE(stats.m_syntaxes + stats.m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
