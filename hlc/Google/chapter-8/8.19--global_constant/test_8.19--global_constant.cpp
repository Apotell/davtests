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

// Source under test: tests/Google/chapter-8/8.19--global_constant.sv
//
//   module class_tb ();
//     class a_cls;
//       const int c = 12;
//     endclass
//   endmodule
//
// IEEE 1800-2023 Sec 8.19 "Constant class properties": a global constant
// class property includes an initial value as part of its declaration and
// cannot be assigned anywhere else. Global constants are typically also
// declared static, but "static" is not written here, so c is still an
// instance property (Sec 8.9). VPI (Sec 37.17) flags a const variable with
// vpiConstantVariable.
//
// Checked:
//   - Module class_tb declares exactly one class, a_cls: user-defined, with
//     no extends clause.
//   - a_cls has exactly one property, c: const (Sec 8.19), type int,
//     initializer 12, public (Sec 8.18: no local/protected qualifier), not
//     static (Sec 8.9).
//   - The file is legal: it compiles without errors.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ClassGlobalConstantTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.19--global_constant.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getACls() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("a_cls", top->getClassDefns());
  }

  static const hldb::Variable *getC() {
    const hldb::ClassDefn *const cls = getACls();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("c", cls->getVariables());
  }
};

TEST_F(ClassGlobalConstantTest, ModuleDeclaresClassACls) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getClassDefns(), nullptr);
  EXPECT_EQ(top->getClassDefns()->size(), 1u);
  const hldb::ClassDefn *const cls = getACls();
  ASSERT_NE(cls, nullptr);
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: a_cls has no extends clause";
}

TEST_F(ClassGlobalConstantTest, ClassHasOnePropertyC) {
  const hldb::ClassDefn *const cls = getACls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 1u);
  EXPECT_NE(getC(), nullptr);
}

// The crux of this file.
TEST_F(ClassGlobalConstantTest, PropertyCIsConstant) {
  const hldb::Variable *const c = getC();
  ASSERT_NE(c, nullptr);
  EXPECT_TRUE(c->getConstantVariable()) << "Sec 8.19: 'c' is declared with the 'const' qualifier";
}

TEST_F(ClassGlobalConstantTest, PropertyCIsIntInitializedToTwelve) {
  const hldb::Variable *const c = getC();
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getTypespec(), nullptr);
  const hldb::IntTypespec *const type = c->getTypespec()->getActual<hldb::IntTypespec>();
  ASSERT_NE(type, nullptr) << "'c' is declared int";
  EXPECT_TRUE(hldb::getSigned(type)) << "Sec 6.11: int is signed";
  const hldb::Constant *const init = c->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "Sec 8.19: a global constant includes its initial value in its declaration";
  EXPECT_EQ(init->getDecompile(), std::string_view("12"));
}

TEST_F(ClassGlobalConstantTest, PropertyCIsPublicInstanceProperty) {
  const hldb::Variable *const c = getC();
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier is written";
  EXPECT_TRUE(c->getAutomatic()) << "Sec 8.9: 'static' is not written, so 'c' is an instance property";
}

TEST_F(ClassGlobalConstantTest, CompilesWithoutErrors) {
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
