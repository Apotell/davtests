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

// Typedefs as class members (IEEE 1800-2023 Sec 8.3, Sec 6.18):
//
//   class fun_with_typedef_members;
//   typedef struct { int i; bool b; } mystruct;            // line 7
//   typedef enum { RED, GREEN, BLUE } colors;              // line 8
//   typedef virtual blah_if harness_if;                     // line 9
//   typedef virtual interface blah_if harness_if;           // line 10
//   typedef virtual blah_if#(N) foo_if;                     // line 11
//   typedef virtual blah_if#(N).modport_id foo_if;          // line 12
//   endclass
//
// The source shall be rejected:
// - UnsupportedTypespec: a type name shall resolve to a declared type (Sec 6.18, Sec 26.3). bool is not a SystemVerilog
// type.
// - CompUndefinedInterface: a virtual interface type shall name a declared interface (Sec 25.9).
// - CompMultiplyDefinedTypedef: harness_if and foo_if are each declared twice in the class (Sec 3.13).
// - CompUndefinedVariable: every name used in an expression shall resolve to a declaration (Sec 23.9); an
// implicit net is never created for these uses (Sec 6.10). N is such a name.
//
// Source: tests/Google/generic/member/class_member_test_47.sv

#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/enum.h>
#include <hldb/enum_const.h>
#include <hldb/struct.h>
#include <hldb/typedef.h>
#include <hldb/typespec_member.h>
#include <hldb/unit.h>

#include <gtest/gtest.h>

namespace hlc {

class ClassMemberTest47Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_member_test_47.hlc"}); }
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

TEST_F(ClassMemberTest47Test, ReportsUnsupportedTypespec) {
  // line 7: typedef struct { int i; bool b; } mystruct;
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, std::string_view("bool"), 7, 25), nullptr) << "bool at line 7";
}

TEST_F(ClassMemberTest47Test, ReportsCompUndefinedInterface) {
  // line 9: typedef virtual blah_if harness_if;
  // line 10: typedef virtual interface blah_if harness_if;
  // line 11: typedef virtual blah_if#(N) foo_if;
  // line 12: typedef virtual blah_if#(N).modport_id foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 9, 17), nullptr)
      << "blah_if at line 9";
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 10, 27), nullptr)
      << "blah_if at line 10";
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 11, 17), nullptr)
      << "blah_if at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedInterface, std::string_view("blah_if"), 12, 17), nullptr)
      << "blah_if at line 12";
}

TEST_F(ClassMemberTest47Test, ReportsCompMultiplyDefinedTypedef) {
  // line 10: typedef virtual interface blah_if harness_if;
  // line 12: typedef virtual blah_if#(N).modport_id foo_if;
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTypedef, std::string_view("harness_if"), 10, 1), nullptr)
      << "harness_if at line 10";
  EXPECT_NE(findEvent(EventType::CompMultiplyDefinedTypedef, std::string_view("foo_if"), 12, 1), nullptr)
      << "foo_if at line 12";
}

TEST_F(ClassMemberTest47Test, ReportsCompUndefinedVariable) {
  // line 11: typedef virtual blah_if#(N) foo_if;
  // line 12: typedef virtual blah_if#(N).modport_id foo_if;
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 11, 26), nullptr) << "N at line 11";
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, std::string_view("N"), 12, 26), nullptr) << "N at line 12";
}

TEST_F(ClassMemberTest47Test, ClassDeclaresTheTypedefs) {
  const hldb::ClassDefn *const c = getClass("fun_with_typedef_members");
  ASSERT_NE(c, nullptr) << "class 'fun_with_typedef_members' not found";
  for (std::string_view name : {"mystruct", "colors", "harness_if", "foo_if"}) {
    EXPECT_NE(hldb::findByName<hldb::Typedef>(name, c->getTypedefs()), nullptr) << "typedef '" << name << "' not found";
  }
}

TEST_F(ClassMemberTest47Test, StructHasMembersIAndB) {
  const hldb::ClassDefn *const c = getClass("fun_with_typedef_members");
  ASSERT_NE(c, nullptr) << "class 'fun_with_typedef_members' not found";
  ASSERT_NE(c->getStructs(), nullptr);
  ASSERT_EQ(c->getStructs()->size(), 1u);
  const hldb::Struct *const s = c->getStructs()->at(0);
  EXPECT_FALSE(s->getPacked()) << "struct { ... } without packed is unpacked (Sec 7.2)";
  ASSERT_NE(s->getMembers(), nullptr);
  ASSERT_EQ(s->getMembers()->size(), 2u);
  EXPECT_EQ(s->getMembers()->at(0)->getName(), std::string_view("i"));
  EXPECT_EQ(s->getMembers()->at(1)->getName(), std::string_view("b"));
}

TEST_F(ClassMemberTest47Test, EnumHasRedGreenBlue) {
  const hldb::ClassDefn *const c = getClass("fun_with_typedef_members");
  ASSERT_NE(c, nullptr) << "class 'fun_with_typedef_members' not found";
  ASSERT_NE(c->getEnums(), nullptr);
  ASSERT_EQ(c->getEnums()->size(), 1u);
  const hldb::Enum *const e = c->getEnums()->at(0);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  ASSERT_EQ(e->getEnumConsts()->size(), 3u);
  EXPECT_EQ(e->getEnumConsts()->at(0)->getName(), std::string_view("RED"));
  EXPECT_EQ(e->getEnumConsts()->at(1)->getName(), std::string_view("GREEN"));
  EXPECT_EQ(e->getEnumConsts()->at(2)->getName(), std::string_view("BLUE"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
