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

// IEEE 1800-2023 Sec 26.3: "Importing does not copy the declaration of that identifier into the
// importing scope. The imported identifier shall not be visible outside that importing scope by
// hierarchical reference into that scope." Module child imports p::* and uses x (line 30), which
// binds to p::x. In top, "c.x" (line 35) reaches into the instance c of child for an x that child
// only imports: an error. Hierarchical references are resolved through the instance tree, so that
// check applies to an elaborated design only.
// Source: tests/Google/chapter-26/26.3--pkg_import_hier_ref_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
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

class PkgImportHierRefErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_import_hier_ref_err.hlc"}); }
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

TEST_F(PkgImportHierRefErrTest, ChildXBindsToPackageX) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Variable *const expected = hldb::findByName<hldb::Variable>("x", pkg->getVariables());
  ASSERT_NE(expected, nullptr) << "p's x not found";
  const hldb::Module *const scope = getModule("child");
  ASSERT_NE(scope, nullptr) << "module child not found";
  const hldb::Variable *const v = hldb::findByName<hldb::Variable>("y", scope->getVariables());
  ASSERT_NE(v, nullptr) << "variable y not found in child";
  const hldb::RefObj *const ref = v->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "y is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.3: the reference resolves";
  EXPECT_EQ(ref->getActual(), expected) << "26.3: the reference binds to p::x";
}

TEST_F(PkgImportHierRefErrTest, ReportsErrorOnHierarchicalReference) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  if (!m_design->getElaborated()) {
    GTEST_SKIP() << "c.x is resolved through the instance c of child, which exists in an elaborated design only; "
                    "the check runs once the design is elaborated (IEEE 1800-2023 Sec 26.3).";
  }
  EXPECT_TRUE(hasErrorOnLine(35)) << "26.3: c.x does not see the x child imports from p";
  EXPECT_GE(m_session->getEventListener()->getStats().m_errors, 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
