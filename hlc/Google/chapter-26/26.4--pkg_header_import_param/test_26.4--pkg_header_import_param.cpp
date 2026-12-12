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

// IEEE 1800-2023 Sec 26.4: "Package items that are imported as part of a module, interface, or
// program header are visible throughout the module, interface, or program, including in parameter
// and port declarations." Module m imports p::* in its header (line 28); the parameter port list
// (line 29) declares INIT of type p::word_t and defaults N to p's W, and port d (line 30) is of
// type p::word_t.
// Source: tests/Google/chapter-26/26.4--pkg_header_import_param.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/parameter.h>
#include <hldb/port.h>
#include <hldb/ref_obj.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgHeaderImportParamTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.4--pkg_header_import_param.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Verifies that the type of 'object' is the typedef 'type' declared in package 'pkg'.
  static void ExpectTypedef(const hldb::Any *object, std::string_view pkg, std::string_view type,
                            std::string_view what) {
    ASSERT_NE(object, nullptr) << what << " not found";
    const hldb::Package *const p = getPkg(pkg);
    ASSERT_NE(p, nullptr) << "package " << pkg << " not found";
    const hldb::Typedef *const expected = hldb::findByName<hldb::Typedef>(type, p->getTypedefs());
    ASSERT_NE(expected, nullptr) << "typedef " << type << " not found in " << pkg;
    const hldb::TypedefTypespec *const tts = hldb::getTypespec<hldb::TypedefTypespec>(object);
    ASSERT_NE(tts, nullptr) << "26.4: the type of " << what << " resolves to a typedef";
    EXPECT_EQ(tts->getTypedef(), expected) << "26.4: " << what << " is of type " << pkg << "::" << type;
  }
};

TEST_F(PkgHeaderImportParamTest, ParameterTypeIsPackageType) {
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr) << "module m not found";
  ExpectTypedef(hldb::findByName<hldb::Parameter>("INIT", m->getParameters()), "p", "word_t", "parameter INIT");
}

TEST_F(PkgHeaderImportParamTest, ParameterDefaultBindsToPackageConstant) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Parameter *const expected = hldb::findByName<hldb::Parameter>("W", pkg->getParameters());
  ASSERT_NE(expected, nullptr) << "p's W not found";
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  const hldb::Parameter *const param = hldb::findByName<hldb::Parameter>("N", m->getParameters());
  ASSERT_NE(param, nullptr) << "parameter N not found";
  const hldb::RefObj *const ref = param->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "the default of N is a reference";
  EXPECT_EQ(ref->getActual(), expected) << "26.4: W in the parameter port list is p's W";
}

TEST_F(PkgHeaderImportParamTest, PortTypeIsPackageType) {
  const hldb::Module *const scope = getModule("m");
  ASSERT_NE(scope, nullptr);
  ExpectTypedef(hldb::findByName<hldb::Port>("d", scope->getPorts()), "p", "word_t", "port d");
}

TEST_F(PkgHeaderImportParamTest, NoErrors) {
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
