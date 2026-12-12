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

// Source under test: tests/Google/chapter-8/8.18--var_local.sv
//
//   module class_tb ();
//     class a_cls;
//       local int a_loc = 2;
//     endclass
//   endmodule
//
// IEEE 1800-2023 Sec 8.18 "Data hiding and encapsulation": a member
// identified as local is available only to methods inside the class. VPI
// (Sec 37.17, variables) reports a class property's vpiVisibility as
// vpiPublicVis, vpiProtectedVis or vpiLocalVis.
//
// Checked:
//   - Module class_tb declares exactly one class, a_cls: user-defined, with
//     no extends clause.
//   - a_cls has exactly one property, a_loc: visibility vpiLocalVis (Sec
//     8.18), type int, initializer 2, not const (Sec 8.19), not static (Sec
//     8.9), so it is allocated per object.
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

class ClassVarLocalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.18--var_local.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getACls() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("a_cls", top->getClassDefns());
  }

  static const hldb::Variable *getALoc() {
    const hldb::ClassDefn *const cls = getACls();
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("a_loc", cls->getVariables());
  }
};

TEST_F(ClassVarLocalTest, ModuleDeclaresClassACls) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getClassDefns(), nullptr);
  EXPECT_EQ(top->getClassDefns()->size(), 1u);
  const hldb::ClassDefn *const cls = getACls();
  ASSERT_NE(cls, nullptr);
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: a_cls has no extends clause";
}

TEST_F(ClassVarLocalTest, ClassHasOnePropertyALoc) {
  const hldb::ClassDefn *const cls = getACls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 1u);
  EXPECT_NE(getALoc(), nullptr);
}

// The crux of this file.
TEST_F(ClassVarLocalTest, PropertyALocIsLocal) {
  const hldb::Variable *const aLoc = getALoc();
  ASSERT_NE(aLoc, nullptr);
  EXPECT_EQ(aLoc->getVisibility(), vpiLocalVis) << "Sec 8.18: 'a_loc' is declared with the 'local' qualifier";
}

TEST_F(ClassVarLocalTest, PropertyALocIsIntWithInitializerTwo) {
  const hldb::Variable *const aLoc = getALoc();
  ASSERT_NE(aLoc, nullptr);
  ASSERT_NE(aLoc->getTypespec(), nullptr);
  const hldb::IntTypespec *const type = aLoc->getTypespec()->getActual<hldb::IntTypespec>();
  ASSERT_NE(type, nullptr) << "'a_loc' is declared int";
  EXPECT_TRUE(hldb::getSigned(type)) << "Sec 6.11: int is signed";
  const hldb::Constant *const init = aLoc->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "'local int a_loc = 2;' has an initializer";
  EXPECT_EQ(init->getDecompile(), std::string_view("2"));
}

TEST_F(ClassVarLocalTest, PropertyALocIsNonConstInstanceProperty) {
  const hldb::Variable *const aLoc = getALoc();
  ASSERT_NE(aLoc, nullptr);
  EXPECT_FALSE(aLoc->getConstantVariable()) << "Sec 8.19: 'const' is not written";
  EXPECT_TRUE(aLoc->getAutomatic()) << "Sec 8.9: 'static' is not written, so each object has its own 'a_loc'";
}

TEST_F(ClassVarLocalTest, CompilesWithoutErrors) {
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
