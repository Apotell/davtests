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

// IEEE 1800-2023 Sec 26.2: the example package ComplexPkg declares the struct type Complex and the
// functions add and mul, each returning Complex and taking two Complex arguments a and b ("b" has
// no type of its own and inherits Complex from "a", Sec 13.4). The package is closed with the
// end label ": ComplexPkg".
// Source: tests/Google/chapter-26/26.2--pkg_complex_example.sv

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/io_decl.h>
#include <hldb/package.h>
#include <hldb/ref_typespec.h>
#include <hldb/short_real_typespec.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec_member.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string>
#include <string_view>

namespace hlc {

class PkgComplexExampleTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--pkg_complex_example.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPkg() {
    return hldb::findByName<hldb::Package>("ComplexPkg", m_design->getAllPackages());
  }

  // Verifies that 'ref' names the type Complex declared in ComplexPkg.
  static void ExpectIsComplex(const hldb::RefTypespec *ref, const hldb::Typedef *complex, std::string_view what) {
    ASSERT_NE(ref, nullptr) << what << " has a type";
    const hldb::TypedefTypespec *const tts = ref->getActual<hldb::TypedefTypespec>();
    ASSERT_NE(tts, nullptr) << what << " is of a typedef'd type";
    EXPECT_EQ(tts->getTypedef(), complex) << what << " is of type ComplexPkg::Complex";
  }

  // Verifies that function 'name' returns Complex and takes the Complex inputs a and b.
  static void ExpectComplexFunction(std::string_view name) {
    const hldb::Package *const pkg = getPkg();
    ASSERT_NE(pkg, nullptr);
    const hldb::Typedef *const complex = hldb::findByName<hldb::Typedef>("Complex", pkg->getTypedefs());
    ASSERT_NE(complex, nullptr) << "typedef Complex not found";
    const hldb::Function *const f = hldb::findByName<hldb::Function>(name, pkg->getTaskFuncs());
    ASSERT_NE(f, nullptr) << "function " << name << " not found in ComplexPkg";
    ExpectIsComplex(f->getReturn(), complex, std::string(name) + "'s return value");
    for (std::string_view arg : {"a", "b"}) {
      const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>(arg, f->getIODecls());
      ASSERT_NE(io, nullptr) << "argument " << arg << " of " << name << " not found";
      EXPECT_EQ(io->getDirection(), vpiInput) << "argument " << arg << " of " << name;
      ExpectIsComplex(io->getTypespec(), complex, "argument " + std::string(arg) + " of " + std::string(name));
    }
  }
};

TEST_F(PkgComplexExampleTest, PackageHasEndLabel) {
  const hldb::Package *const pkg = getPkg();
  ASSERT_NE(pkg, nullptr) << "package ComplexPkg not found";
  EXPECT_EQ(pkg->getEndLabel(), std::string_view("ComplexPkg"));
}

// Lines 24-26: typedef struct { shortreal i, r; } Complex;
TEST_F(PkgComplexExampleTest, ComplexIsUnpackedStructOfTwoShortreals) {
  const hldb::Package *const pkg = getPkg();
  ASSERT_NE(pkg, nullptr);
  const hldb::Typedef *const complex = hldb::findByName<hldb::Typedef>("Complex", pkg->getTypedefs());
  ASSERT_NE(complex, nullptr) << "typedef Complex not found in ComplexPkg";
  const hldb::StructTypespec *const st = hldb::getActual<hldb::StructTypespec>(complex->getAlias());
  ASSERT_NE(st, nullptr) << "Complex is a struct type";
  const hldb::Struct *const s = st->getStruct();
  ASSERT_NE(s, nullptr);
  EXPECT_FALSE(s->getPacked()) << "struct without 'packed' is unpacked (Sec 7.2)";
  for (std::string_view member : {"i", "r"}) {
    const hldb::TypespecMember *const m = hldb::findByName<hldb::TypespecMember>(member, s->getMembers());
    ASSERT_NE(m, nullptr) << "member " << member << " not found";
    const hldb::Typespec *const ts = hldb::getActual<hldb::Typespec>(m->getTypespec());
    ASSERT_NE(ts, nullptr) << "member " << member << " has a type";
    EXPECT_EQ(ts->getAnyType(), hldb::AnyType::ShortRealTypespec) << "member " << member << " is a shortreal";
  }
}

// Line 28: function Complex add(Complex a, b);
TEST_F(PkgComplexExampleTest, AddReturnsAndTakesComplex) { ExpectComplexFunction("add"); }

// Line 33: function Complex mul(Complex a, b);
TEST_F(PkgComplexExampleTest, MulReturnsAndTakesComplex) { ExpectComplexFunction("mul"); }

TEST_F(PkgComplexExampleTest, NoErrors) {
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
