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

// A class constructor with arguments of undeclared types (IEEE 1800-2023 Sec 8.3, Sec 8.7):
//
//   class constructible;
//   function new (foo::bar name,                    // line 7
//       virtual interface time_if vif,              // line 8
//       baz#(M,N)::foo bar, bit [K:0] b);           // line 9
//     this.name = name;                             // line 10
//   endfunction
//   endclass
//
// Nothing the arguments name is declared, so the source shall be rejected:
// - UnsupportedTypespec: a type name shall resolve to a declared type (Sec 6.18, Sec 26.3). foo::bar and baz#(M,N)::foo
// name no type.
// - CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// - CompUndefinedVariable: every name used in an expression shall resolve to a declaration (Sec 23.9); an
// implicit net is never created for these uses (Sec 6.10). K, in the range of b, is such a name. M and N, the
// overrides of the undeclared baz, could name types or values, so no particular report is checked for them.
// - CompUndefinedMember: this.name shall name a property or method of the class (Sec 8.11).
//
// Source: tests/Google/generic/member/class_member_test_43.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/interface_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest43Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_43.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The class 'name' declared in a compilation unit of the design, or nullptr.
  static const hldb::ClassDefn *getClass(std::string_view name) {
    if (m_design->getUnits() == nullptr) return nullptr;
    for (const hldb::Unit *const unit : *m_design->getUnits()) {
      if (const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>(name, unit->getClassDefns())) return c;
    }
    return nullptr;
  }
};

TEST_F(ClassMemberTest43Test, ReportsUnsupportedTypespec) {
  // line 7: function new (foo::bar name,
  // line 9: baz#(M,N)::foo bar, bit [K:0] b);
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("foo::bar"), 7, 15), nullptr)
      << "foo::bar at line 7";
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("baz #(M, N)::foo"), 9, 5), nullptr)
      << "baz #(M, N)::foo at line 9";
}

TEST_F(ClassMemberTest43Test, ReportsCompUndefinedInterface) {
  // line 8: virtual interface time_if vif,
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("time_if"), 8, 23), nullptr)
      << "time_if at line 8";
}

TEST_F(ClassMemberTest43Test, ReportsCompUndefinedVariable) {
  // line 9: baz#(M,N)::foo bar, bit [K:0] b);
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("K"), 9, 30), nullptr) << "K at line 9";
}

TEST_F(ClassMemberTest43Test, ReportsCompUndefinedMember) {
  // line 10: this.name = name;
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("name"), 10, 8), nullptr) << "name at line 10";
}

TEST_F(ClassMemberTest43Test, ConstructorDeclaresItsArguments) {
  const hldb::ClassDefn *const c = getClass("constructible");
  ASSERT_NE(c, nullptr) << "class 'constructible' not found";
  const hldb::Function *const ctor = hldb::findByName<hldb::Function>("new", c->getMethods());
  ASSERT_NE(ctor, nullptr) << "constructor 'new' not found";
  {
    const hldb::Variable *const arg = hldb::findByName<hldb::Variable>("name", ctor->getVariables());
    EXPECT_NE(arg, nullptr) << "argument 'name' of new not found";
  }
  {
    const hldb::Variable *const arg = hldb::findByName<hldb::Variable>("vif", ctor->getVariables());
    EXPECT_NE(arg, nullptr) << "argument 'vif' of new not found";
  }
  {
    const hldb::Variable *const arg = hldb::findByName<hldb::Variable>("bar", ctor->getVariables());
    EXPECT_NE(arg, nullptr) << "argument 'bar' of new not found";
  }
  {
    const hldb::Variable *const arg = hldb::findByName<hldb::Variable>("b", ctor->getVariables());
    EXPECT_NE(arg, nullptr) << "argument 'b' of new not found";
  }

  // vif is declared with a virtual interface type (Sec 25.9).
  const hldb::Variable *const vif = hldb::findByName<hldb::Variable>("vif", ctor->getVariables());
  ASSERT_NE(vif, nullptr);
  const hldb::InterfaceTypespec *const ts = hldb::getTypespec<hldb::InterfaceTypespec>(vif);
  ASSERT_NE(ts, nullptr) << "vif shall have an interface type";
  EXPECT_TRUE(ts->getVirtual());
  EXPECT_EQ(ts->getDefName(), std::string_view("time_if"));

  // An argument declared without a direction, with no earlier argument to inherit one from, is an input
  // (Sec 13.4, Sec 13.3).
  ASSERT_NE(ctor->getIODecls(), nullptr);
  for (std::string_view name : {"name", "vif", "bar", "b"}) {
    const hldb::IODecl *const io = hldb::findByName<hldb::IODecl>(name, ctor->getIODecls());
    ASSERT_NE(io, nullptr) << "argument '" << name << "' of new not found";
    EXPECT_EQ(io->getDirection(), vpiInput) << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
