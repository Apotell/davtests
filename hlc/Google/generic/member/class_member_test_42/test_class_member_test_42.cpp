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

// A class constructor with a virtual interface argument (IEEE 1800-2023 Sec 8.3, Sec 8.7):
//
//   class constructible;
//   function new (string name, virtual time_if vif);   // line 7
//     this.name = name;                                // line 8
//   endfunction
//   endclass
//
// The source declares no interface time_if and no property name, so it shall be rejected:
// - CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// - CompUndefinedMember: this.name shall name a property or method of the class (Sec 8.11); the argument
//   name is not a member.
//
// Source: tests/Google/generic/member/class_member_test_42.sv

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

class ClassMemberTest42Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_42.hlc"}); }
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

TEST_F(ClassMemberTest42Test, ReportsCompUndefinedInterface) {
  // line 7: function new (string name, virtual time_if vif);
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("time_if"), 7, 36), nullptr)
      << "time_if at line 7";
}

TEST_F(ClassMemberTest42Test, ReportsCompUndefinedMember) {
  // line 8: this.name = name;
  EXPECT_NE(findEvent(EventType::CompUndefinedMember, std::string_view("name"), 8, 8), nullptr) << "name at line 8";
}

TEST_F(ClassMemberTest42Test, ConstructorDeclaresItsArguments) {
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
  for (std::string_view name : {"name", "vif"}) {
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
