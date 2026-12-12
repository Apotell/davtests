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

// IEEE 1800-2023 Sec 26.3: a wildcard import (m) or an explicit import (n) makes package pc's class C
// visible; Sec 26.6: package pr exports C ("export pc::C"), so an import of pr makes it visible too (o).
// "C #(8) h;" therefore declares a class variable of a specialization of C (Sec 8.25), not a net with a
// delay, which is what the same text means where C names no class.
// Source: tests/Google/chapter-26/26.3--pkg_param_class_through_import.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgParamClassThroughImportTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.3--pkg_param_class_through_import.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Checks that 'variable', declared in module 'moduleName', is a variable of class C with one parameter
  // override.
  static void checkClassVariable(std::string_view moduleName, std::string_view variable) {
    const hldb::Module *const m = hldb::findByDefName<hldb::Module>(moduleName, m_design->getAllModules());
    ASSERT_NE(m, nullptr);
    const hldb::Variable *const v = hldb::findByName<hldb::Variable>(variable, m->getVariables());
    ASSERT_NE(v, nullptr) << "8.25: a variable of a parameterized class, not a net";
    const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(v);
    ASSERT_NE(ts, nullptr) << "8.25: its type is class C";
    ASSERT_NE(ts->getClassDefn(), nullptr);
    EXPECT_EQ(hldb::getDefName(ts->getClassDefn()), std::string_view("C"));
    ASSERT_NE(ts->getParamAssigns(), nullptr);
    EXPECT_EQ(ts->getParamAssigns()->size(), 1u) << "8.25: W is overridden";
  }
};

TEST_F(PkgParamClassThroughImportTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0);
}

TEST_F(PkgParamClassThroughImportTest, WildcardImport) { checkClassVariable("m", "h"); }

TEST_F(PkgParamClassThroughImportTest, ExplicitImport) { checkClassVariable("n", "g"); }

TEST_F(PkgParamClassThroughImportTest, ImportOfAnExportingPackage) { checkClassVariable("o", "k"); }

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
