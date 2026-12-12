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

// IEEE 1800-2023 Sec 26.3, 26.6: a qualified name p::x names a declaration of p, or one p makes
// visible by an export declaration; "By default, declarations imported into a package are not
// visible by way of subsequent imports of that package."
//  - p imports q::* and uses x (line 36) but does not export it: p::x (line 44) names nothing.
//  - p exports q::z (line 38): p::z (line 45) is q's z.
//  - p::y (line 46) is p's own y.
//  - "export qc::C" (line 39) also imports C into p (Sec 26.6), with no import declaration, so
//    "C #(8) h;" (line 40) declares a variable of a specialization of qc's class C (Sec 8.25).
// Source: tests/Google/chapter-26/26.6--pkg_qualified_name_export_err.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class PkgQualifiedNameExportErrTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.6--pkg_qualified_name_export_err.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg(std::string_view name) {
    return hldb::findByName<hldb::Package>(name, m_design->getAllPackages());
  }

  // The variable 'name' declared in package 'pkg', or nullptr.
  static const hldb::Variable *getPkgVar(std::string_view pkg, std::string_view name) {
    const hldb::Package *const p = getPkg(pkg);
    return (p == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, p->getVariables());
  }

  // The reference initializing the variable 'name' of package r.
  static const hldb::RefObj *getInitializer(std::string_view name) {
    const hldb::Variable *const v = getPkgVar("r", name);
    return (v == nullptr) ? nullptr : v->getExpr<hldb::RefObj>();
  }
};

TEST_F(PkgQualifiedNameExportErrTest, QualifiedNameOfAnImportedOnlyNameIsUnbound) {
  const hldb::RefObj *const ref = getInitializer("a");
  ASSERT_NE(ref, nullptr) << "a is initialized with a reference";
  EXPECT_EQ(ref->getActual(), nullptr) << "26.3, 26.6: p imports x but does not export it, so p::x names nothing";
}

TEST_F(PkgQualifiedNameExportErrTest, QualifiedNameOfAnExportedNameIsTheExportedDeclaration) {
  const hldb::Variable *const expected = getPkgVar("q", "z");
  ASSERT_NE(expected, nullptr) << "q's z not found";
  const hldb::RefObj *const ref = getInitializer("b");
  ASSERT_NE(ref, nullptr) << "b is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.6: p exports z";
  EXPECT_EQ(ref->getActual(), expected) << "26.6: p::z is the z p imports from q and exports";
}

TEST_F(PkgQualifiedNameExportErrTest, QualifiedNameOfADeclarationIsTheDeclaration) {
  const hldb::Variable *const expected = getPkgVar("p", "y");
  ASSERT_NE(expected, nullptr) << "p's y not found";
  const hldb::RefObj *const ref = getInitializer("c");
  ASSERT_NE(ref, nullptr) << "c is initialized with a reference";
  ASSERT_NE(ref->getActual(), nullptr) << "26.3: p declares y";
  EXPECT_EQ(ref->getActual(), expected);
}

TEST_F(PkgQualifiedNameExportErrTest, ExplicitExportImportsTheClass) {
  const hldb::Package *const qc = getPkg("qc");
  ASSERT_NE(qc, nullptr);
  const hldb::ClassDefn *const base = hldb::findByDefName<hldb::ClassDefn>("C", qc->getClassDefns());
  ASSERT_NE(base, nullptr) << "qc's class C not found";

  const hldb::Variable *const h = getPkgVar("p", "h");
  ASSERT_NE(h, nullptr) << "8.25: a variable of a parameterized class, not a net";
  const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(h);
  ASSERT_NE(ts, nullptr) << "26.6: export qc::C imports C into p";
  const hldb::ClassDefn *const cd = ts->getClassDefn();
  ASSERT_NE(cd, nullptr);
  EXPECT_EQ(hldb::getDefName(cd), std::string_view("C"));
  EXPECT_TRUE(cd->getIsSpecialization()) << "8.25: C #(8) is a specialization of C";
  EXPECT_EQ(cd->getSpecializedFrom(), base) << "8.25: specialized from qc's C";
}

TEST_F(PkgQualifiedNameExportErrTest, ReportsXNotFoundThroughP) {
  EXPECT_NE(findEvent(EventType::CompUndefinedPackageItem, "x", 44, 14), nullptr)
      << "26.3, 26.6: p only imports x, so p::x names nothing p declares or exports";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
