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
// and port declarations." Module m imports p::* in its header (line 30); in the body, K (line 31)
// binds to p's localparam K and twice(a) (line 32) to p's function twice.
// Source: tests/Google/chapter-26/26.4--pkg_header_import_body.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/package.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgHeaderImportBodyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.4--pkg_header_import_body.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }
};

TEST_F(PkgHeaderImportBodyTest, BodyReferenceBindsToPackageConstant) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Parameter *const k = hldb::findByName<hldb::Parameter>("K", pkg->getParameters());
  ASSERT_NE(k, nullptr) << "p's K not found";
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr) << "module m not found";
  const hldb::Variable *const y = hldb::findByName<hldb::Variable>("y", m->getVariables());
  ASSERT_NE(y, nullptr) << "variable y not found";
  const hldb::RefObj *const ref = y->getExpr<hldb::RefObj>();
  ASSERT_NE(ref, nullptr) << "y is initialized with a reference";
  EXPECT_EQ(ref->getActual(), k) << "26.4: K is p's K";
}

TEST_F(PkgHeaderImportBodyTest, BodyCallBindsToPackageFunction) {
  const hldb::Package *const pkg = getPkg("p");
  ASSERT_NE(pkg, nullptr);
  const hldb::Function *const twice = hldb::findByName<hldb::Function>("twice", pkg->getTaskFuncs());
  ASSERT_NE(twice, nullptr) << "p's twice not found";
  const hldb::Module *const m = getModule("m");
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const z = hldb::findByName<hldb::Variable>("z", m->getVariables());
  ASSERT_NE(z, nullptr) << "variable z not found";
  const hldb::FuncCall *const call = z->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "z is initialized with a function call";
  EXPECT_EQ(call->getTaskFunc(), twice) << "26.4: twice(a) binds to p's twice";
}

TEST_F(PkgHeaderImportBodyTest, NoErrors) {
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
