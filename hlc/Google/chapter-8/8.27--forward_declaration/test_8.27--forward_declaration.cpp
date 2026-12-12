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

// Tests for 8.27--forward_declaration.sv (legal):
//
//   module class_tb ();
//     typedef class C2;
//
//     class C1;
//       C2 c;
//     endclass
//
//     class C2;
//       C1 c;
//     endclass
//   endmodule
//
// IEEE 1800-2023 Sec 8.27 (and Sec 6.18): 'typedef class C2;' is a forward declaration of the class
// C2, so C1 can declare a property of type C2 before C2 is defined. The forward declaration does
// not define a class: the class C2 it names is the one declared later in the same scope.
//
// Checked:
//   - the file compiles without errors;
//   - the module declares exactly one class C1 and exactly one class C2 (the forward typedef does
//     not add a second C2);
//   - the forward typedef C2 is recorded as a 'class' forward typedef;
//   - C1's property c is typed by the class C2 itself, not by the forward typedef;
//   - C1's property c is typed by C2 and C2's property c is typed by C1 (mutual references).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/hldb_vpi_user.h>
#include <hldb/module.h>
#include <hldb/typedef_typespec.h>
#include <hldb/typespec.h>
#include <hldb/variable.h>

#include <cstddef>
#include <string_view>

namespace hlc {

class ForwardDeclarationTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.27--forward_declaration.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }

  static size_t countClassesDefNamed(std::string_view name) {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getClassDefns() == nullptr)) return 0;
    size_t count = 0;
    for (const hldb::ClassDefn *const classDefn : *top->getClassDefns()) {
      if (classDefn->getDefName() == name) ++count;
    }
    return count;
  }

  // The class the declared type of property 'c' of class 'owner' names, looking through any typedef.
  static const hldb::ClassDefn *getPropertyCClass(std::string_view owner) {
    const hldb::ClassDefn *const classDefn = getClass(owner);
    if (classDefn == nullptr) return nullptr;
    const hldb::Variable *const c = hldb::findByName<hldb::Variable>("c", classDefn->getVariables());
    const hldb::ClassTypespec *const ct = hldb::getTypedefTarget<hldb::ClassTypespec>(c);
    return (ct == nullptr) ? nullptr : ct->getClassDefn();
  }
};

TEST_F(ForwardDeclarationTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ForwardDeclarationTest, ModuleDeclaresClassesC1AndC2Once) {
  EXPECT_EQ(countClassesDefNamed("C1"), 1u);
  EXPECT_EQ(countClassesDefNamed("C2"), 1u)
      << "Sec 8.27: 'typedef class C2;' only forward-declares C2; the class is defined once";
  const hldb::ClassDefn *const c1 = getClass("C1");
  ASSERT_NE(c1, nullptr);
  EXPECT_FALSE(c1->getIsInterfaceClass());
  const hldb::ClassDefn *const c2 = getClass("C2");
  ASSERT_NE(c2, nullptr);
  EXPECT_FALSE(c2->getIsInterfaceClass());
}

TEST_F(ForwardDeclarationTest, ForwardTypedefIsClassKind) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const forward = hldb::findByName<hldb::TypedefTypespec>("C2", top->getTypespecs());
  ASSERT_NE(forward, nullptr) << "'typedef class C2;' declares the forward type C2 in class_tb";
  EXPECT_EQ(forward->getKind(), vpiTypedefKindClass) << "Sec 6.18: the forward typedef is written 'typedef class'";
}

TEST_F(ForwardDeclarationTest, C1PropertyCBindsPastTheForwardTypedef) {
  // Sec 6.18: a forward typedef only announces the name; the name denotes the type defined later in the same
  // scope. 'C2 c;' in C1 is therefore typed by the class C2 itself, not by the forward typedef.
  const hldb::ClassDefn *const c1 = getClass("C1");
  ASSERT_NE(c1, nullptr);
  const hldb::Variable *const c = hldb::findByName<hldb::Variable>("c", c1->getVariables());
  ASSERT_NE(c, nullptr) << "property c of C1 not found";
  const hldb::Typespec *const typespec = hldb::getTypespec(c);
  ASSERT_NE(typespec, nullptr) << "the type of c is not bound";
  ASSERT_EQ(typespec->getAnyType(), hldb::AnyType::ClassTypespec)
      << "'C2 c;' binds to the class C2, past the forward typedef 'typedef class C2;'";
  EXPECT_EQ(hldb::getTypespec<hldb::ClassTypespec>(c)->getClassDefn(), getClass("C2"));
}

TEST_F(ForwardDeclarationTest, C1PropertyCIsTypedC2) {
  const hldb::ClassDefn *const c2 = getClass("C2");
  ASSERT_NE(c2, nullptr);
  EXPECT_EQ(getPropertyCClass("C1"), c2)
      << "Sec 8.27: 'C2 c;' in C1, written before C2 is defined, is a handle of class C2";
}

TEST_F(ForwardDeclarationTest, C2PropertyCIsTypedC1) {
  const hldb::ClassDefn *const c1 = getClass("C1");
  ASSERT_NE(c1, nullptr);
  EXPECT_EQ(getPropertyCClass("C2"), c1) << "'C1 c;' in C2 is a handle of class C1";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
