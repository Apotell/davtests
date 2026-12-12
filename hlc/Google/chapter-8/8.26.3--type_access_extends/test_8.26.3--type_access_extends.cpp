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

// Tests for tests/Google/chapter-8/8.26.3--type_access_extends.sv (tags: 8.26.3)
//
//   15  module class_tb ();
//   16    interface class ihello;
//   17      typedef int int_t;
//   18      pure virtual function void hello(int_t val);
//   19    endclass
//   20
//   21    interface class ihello_ex extends ihello;
//   22      pure virtual function void hello_ex(int_t v1, int_t v2);
//   23    endclass
//   24  endmodule
//
// IEEE 1800-2023:
//   - Sec 8.26: an interface class may contain type declarations and pure
//     virtual method prototypes.
//   - Sec 8.26.3: an interface class may extend other interface classes, and
//     the type declarations of an extended interface class are inherited by
//     the extending interface class, so the bare 'int_t' on line 22 names
//     ihello's typedef. (Contrast with 'implements', which does not inherit
//     type declarations.)
//   - Sec 6.18: 'typedef int int_t;' names the type int.
//   - Sec 13.4: a function argument with no direction is an input.
//
// Checked:
//   - The file compiles without errors.
//   - ihello is an interface class with no extends/implements; it declares
//     the typedef int_t aliasing int, and one pure virtual void function
//     prototype hello with one input argument val of type int_t.
//   - ihello_ex is an interface class whose extends list names exactly
//     ihello (resolving to it), and which implements nothing; ihello_ex is a
//     derived class of ihello; ihello_ex declares no typedef of its own.
//   - ihello_ex declares one pure virtual void function prototype hello_ex
//     with two input arguments, v1 then v2, both of type int_t resolving to
//     ihello's typedef.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function_decl.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/void_typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class TypeAccessExtendsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.3--type_access_extends.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    if (m_design == nullptr) return nullptr;
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }

  // The typedef int_t declared in ihello (line 17).
  static const hldb::Typedef *getIntT() {
    const hldb::ClassDefn *const ihello = getClass("ihello");
    if (ihello == nullptr) return nullptr;
    return hldb::findByName<hldb::Typedef>("int_t", ihello->getTypedefs());
  }

  static const hldb::FunctionDecl *getPrototype(std::string_view className, std::string_view name) {
    const hldb::ClassDefn *const cls = getClass(className);
    if (cls == nullptr) return nullptr;
    return hldb::findByName<hldb::FunctionDecl>(name, cls->getTaskFuncDecls());
  }

  // 'argument' is an input declared with type int_t, naming ihello's typedef.
  static void checkIntTArgument(const hldb::IODecl *argument, std::string_view name) {
    ASSERT_NE(argument, nullptr);
    EXPECT_EQ(argument->getName(), name);
    EXPECT_EQ(argument->getDirection(), vpiInput) << "Sec 13.4: no direction is written, so it is an input";
    const hldb::RefTypespec *const type = argument->getTypespec();
    ASSERT_NE(type, nullptr) << name << " is declared 'int_t " << name << "'";
    EXPECT_EQ(type->getName(), std::string_view("int_t"));
    const hldb::TypedefTypespec *const typedefType = type->getActual<hldb::TypedefTypespec>();
    ASSERT_NE(typedefType, nullptr) << "int_t should resolve to a typedef";
    ASSERT_NE(getIntT(), nullptr);
    EXPECT_EQ(typedefType->getTypedef(), getIntT()) << "int_t is ihello's typedef";
  }

  // 'prototype' is a pure virtual void function method without implementation.
  static void checkPureVirtualVoid(const hldb::FunctionDecl *prototype) {
    ASSERT_NE(prototype, nullptr);
    EXPECT_TRUE(prototype->getMethod());
    EXPECT_TRUE(prototype->getVirtual()) << "Sec 8.26: declared 'virtual'";
    EXPECT_TRUE(prototype->getPure()) << "Sec 8.21: declared 'pure'";
    EXPECT_EQ(prototype->getTaskFunc(), nullptr) << "Sec 8.21: no implementation";
    ASSERT_NE(prototype->getReturn(), nullptr);
    ASSERT_NE(prototype->getReturn()->getActual(), nullptr);
    EXPECT_EQ(prototype->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec) << "Sec 13.4.1";
  }
};

TEST_F(TypeAccessExtendsTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Line 16: 'interface class ihello;' (Sec 8.26).
TEST_F(TypeAccessExtendsTest, IhelloIsInterfaceClass) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr) << "interface class 'ihello' not found";
  EXPECT_TRUE(ihello->getIsInterfaceClass());
  EXPECT_EQ(ihello->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(ihello->getExtends(), nullptr) << "no 'extends' is written";
  EXPECT_EQ(ihello->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";
  EXPECT_TRUE((ihello->getMethods() == nullptr) || ihello->getMethods()->empty())
      << "Sec 8.21: a pure virtual method has no implementation";
}

// Line 17: 'typedef int int_t;' inside ihello (Sec 6.18, 8.26).
TEST_F(TypeAccessExtendsTest, IhelloDeclaresTypedefIntT) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  ASSERT_NE(ihello->getTypedefs(), nullptr);
  EXPECT_EQ(ihello->getTypedefs()->size(), 1u);
  const hldb::Typedef *const intT = getIntT();
  ASSERT_NE(intT, nullptr) << "typedef 'int_t' not found in ihello";
  ASSERT_NE(intT->getAlias(), nullptr);
  const hldb::IntTypespec *const intType = intT->getAlias()->getActual<hldb::IntTypespec>();
  ASSERT_NE(intType, nullptr) << "int_t aliases int";
  EXPECT_TRUE(intType->getSigned()) << "Sec 6.11: int is signed";
}

// Line 18: 'pure virtual function void hello(int_t val);'.
TEST_F(TypeAccessExtendsTest, IhelloHasPrototypeHelloWithIntTArgument) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  ASSERT_NE(ihello->getTaskFuncDecls(), nullptr);
  EXPECT_EQ(ihello->getTaskFuncDecls()->size(), 1u);
  const hldb::FunctionDecl *const hello = getPrototype("ihello", "hello");
  ASSERT_NE(hello, nullptr) << "function prototype 'hello' not found";
  checkPureVirtualVoid(hello);
  ASSERT_NE(hello->getIODecls(), nullptr);
  ASSERT_EQ(hello->getIODecls()->size(), 1u);
  checkIntTArgument(hello->getIODecls()->at(0), "val");
}

// Line 21: 'interface class ihello_ex extends ihello;' (Sec 8.26.3).
TEST_F(TypeAccessExtendsTest, IhelloExExtendsIhello) {
  const hldb::ClassDefn *const ihelloEx = getClass("ihello_ex");
  ASSERT_NE(ihelloEx, nullptr) << "interface class 'ihello_ex' not found";
  EXPECT_TRUE(ihelloEx->getIsInterfaceClass());
  EXPECT_EQ(ihelloEx->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(ihelloEx->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";

  const hldb::Extends *const extends = ihelloEx->getExtends();
  ASSERT_NE(extends, nullptr) << "Sec 8.26.3: an 'extends' list is written";
  const hldb::RefTypespecCollection *const types = extends->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 1u) << "'extends ihello' names one interface class";
  EXPECT_EQ(types->at(0)->getName(), std::string_view("ihello"));
  const hldb::ClassTypespec *const ihelloType = types->at(0)->getActual<hldb::ClassTypespec>();
  ASSERT_NE(ihelloType, nullptr);
  EXPECT_EQ(ihelloType->getClassDefn(), getClass("ihello"));
}

TEST_F(TypeAccessExtendsTest, IhelloExIsDerivedClassOfIhello) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_NE(hldb::findByDefName<hldb::ClassDefn>("ihello_ex", ihello->getDerivedClasses()), nullptr)
      << "ihello_ex extends ihello";
}

// ihello_ex declares no type of its own: int_t is the inherited one.
TEST_F(TypeAccessExtendsTest, IhelloExDeclaresNoTypedef) {
  const hldb::ClassDefn *const ihelloEx = getClass("ihello_ex");
  ASSERT_NE(ihelloEx, nullptr);
  EXPECT_TRUE((ihelloEx->getTypedefs() == nullptr) || ihelloEx->getTypedefs()->empty());
  EXPECT_TRUE((ihelloEx->getMethods() == nullptr) || ihelloEx->getMethods()->empty())
      << "Sec 8.21: a pure virtual method has no implementation";
}

// Line 22: 'pure virtual function void hello_ex(int_t v1, int_t v2);' -- the
// bare int_t is ihello's typedef, inherited through 'extends' (Sec 8.26.3).
TEST_F(TypeAccessExtendsTest, IhelloExPrototypeUsesInheritedIntT) {
  const hldb::ClassDefn *const ihelloEx = getClass("ihello_ex");
  ASSERT_NE(ihelloEx, nullptr);
  ASSERT_NE(ihelloEx->getTaskFuncDecls(), nullptr);
  EXPECT_EQ(ihelloEx->getTaskFuncDecls()->size(), 1u) << "ihello_ex declares only hello_ex";
  const hldb::FunctionDecl *const helloEx = getPrototype("ihello_ex", "hello_ex");
  ASSERT_NE(helloEx, nullptr) << "function prototype 'hello_ex' not found";
  checkPureVirtualVoid(helloEx);
  ASSERT_NE(helloEx->getIODecls(), nullptr);
  ASSERT_EQ(helloEx->getIODecls()->size(), 2u);
  checkIntTArgument(helloEx->getIODecls()->at(0), "v1");
  checkIntTArgument(helloEx->getIODecls()->at(1), "v2");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
