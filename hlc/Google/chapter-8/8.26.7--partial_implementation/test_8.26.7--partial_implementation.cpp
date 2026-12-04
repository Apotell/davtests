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

// Tests for 8.26.7--partial_implementation.sv (tags: 8.26.7)
//   15  module class_tb ();
//   16    interface class ihello;
//   17      pure virtual function void hello();
//   18      pure virtual function void world();
//   19    endclass
//   21    virtual class vhello implements ihello;
//   22      virtual function void hello();
//   23        $display("hello");
//   24      endfunction
//   25      pure virtual function void world();
//   26    endclass
//   28    class helloworld extends vhello;
//   29      virtual function void world();
//   30        $display("world");
//   31      endfunction
//   32    endclass
//   34    helloworld obj;
//   36    initial begin
//   37      obj = new;
//   39      obj.hello();
//   40      obj.world();
//   41    end
//   42  endmodule
//
// IEEE 1800-2023 Sec 8.26.7 (partial implementation): a virtual (abstract) class may implement an
// interface class partially, provided every method it does not implement is re-declared as a pure
// virtual prototype. vhello implements hello and re-declares world 'pure virtual'; the concrete
// class helloworld extends vhello and implements world (Sec 8.21). The file is legal.
//
// Checked:
//   - ihello is an interface class with two pure virtual prototypes, hello and world, both
//     returning void with no arguments.
//   - vhello is a virtual, non-interface class that implements ihello and extends nothing; it
//     implements hello (virtual, with a body) and declares world as a pure virtual prototype,
//     with no implementation of world.
//   - helloworld is a non-virtual, non-interface class extending vhello, implementing nothing
//     directly; it implements world (virtual, with a body) and declares no prototype.
//   - obj is a helloworld handle; 'obj.hello()' calls vhello's hello (inherited) and
//     'obj.world()' calls helloworld's world.
//   - The file compiles without errors.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/implements.h>
#include <hldb/initial.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/variable.h>
#include <hldb/void_typespec.h>

#include <string_view>

namespace hlc {

class PartialImplementationTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.7--partial_implementation.hlc"}); }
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

  // The implementation (method with a body) 'methodName' of 'className', or nullptr.
  static const hldb::Function *getImplementation(std::string_view className, std::string_view methodName) {
    const hldb::ClassDefn *const cls = getClass(className);
    if (cls == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>(methodName, cls->getMethods());
  }

  // The statements of the initial block, or nullptr.
  static const hldb::AnyCollection *getInitialStmts() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr) || (top->getProcesses()->size() != 1)) return nullptr;
    const hldb::Initial *const initial = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    if (initial == nullptr) return nullptr;
    const hldb::Begin *const begin = initial->getStmt<hldb::Begin>();
    if (begin == nullptr) return nullptr;
    return begin->getStmts();
  }

  // Checks a pure virtual 'function void <name>();' prototype of 'cls'.
  static void checkPureVirtualVoidPrototype(const hldb::ClassDefn *cls, std::string_view name) {
    ASSERT_NE(cls, nullptr);
    const hldb::FunctionDecl *const prototype = hldb::findByName<hldb::FunctionDecl>(name, cls->getTaskFuncDecls());
    ASSERT_NE(prototype, nullptr) << cls->getDefName() << " declares the prototype " << name;
    EXPECT_TRUE(prototype->getMethod()) << name << " is declared in the body of " << cls->getDefName();
    EXPECT_TRUE(prototype->getVirtual()) << "Sec 8.21: " << name << " is declared 'pure virtual'";
    EXPECT_TRUE(prototype->getPure()) << "Sec 8.21: " << name << " is declared 'pure virtual'";
    EXPECT_TRUE(prototype->getIODecls() == nullptr || prototype->getIODecls()->empty()) << name << " has no arguments";
    ASSERT_NE(prototype->getReturn(), nullptr);
    ASSERT_NE(prototype->getReturn()->getActual(), nullptr);
    EXPECT_EQ(prototype->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);
  }

  // Checks the implementation 'virtual function void <name>(); ... endfunction' of 'className'.
  static void checkVirtualVoidImplementation(std::string_view className, std::string_view name) {
    const hldb::Function *const method = getImplementation(className, name);
    ASSERT_NE(method, nullptr) << className << " implements " << name;
    EXPECT_TRUE(method->getMethod()) << name << " is declared in the body of " << className;
    EXPECT_TRUE(method->getVirtual()) << "Sec 8.20: " << name << " is declared 'virtual'";
    EXPECT_FALSE(method->getPure()) << name << " has an implementation";
    EXPECT_NE(method->getStmt(), nullptr) << name << " has a body";
    EXPECT_TRUE(method->getIODecls() == nullptr || method->getIODecls()->empty()) << name << " has no arguments";
    ASSERT_NE(method->getReturn(), nullptr);
    ASSERT_NE(method->getReturn()->getActual(), nullptr);
    EXPECT_EQ(method->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);
  }
};

TEST_F(PartialImplementationTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

// Lines 16-19: ihello declares the prototypes hello and world.
TEST_F(PartialImplementationTest, IHelloDeclaresHelloAndWorld) {
  const hldb::ClassDefn *const ihello = getClass("ihello");
  ASSERT_NE(ihello, nullptr);
  EXPECT_TRUE(ihello->getIsInterfaceClass()) << "Sec 8.26: ihello is declared 'interface class'";
  EXPECT_EQ(ihello->getExtends(), nullptr);
  EXPECT_EQ(ihello->getImplements(), nullptr);
  EXPECT_TRUE(ihello->getMethods() == nullptr || ihello->getMethods()->empty())
      << "Sec 8.26: an interface class has only pure virtual prototypes";
  ASSERT_NE(ihello->getTaskFuncDecls(), nullptr);
  EXPECT_EQ(ihello->getTaskFuncDecls()->size(), 2u);
  checkPureVirtualVoidPrototype(ihello, "hello");
  checkPureVirtualVoidPrototype(ihello, "world");
}

// Line 21: 'virtual class vhello implements ihello;' -- an abstract class (Sec 8.21) implementing
// an interface class (Sec 8.26.2).
TEST_F(PartialImplementationTest, VhelloIsVirtualClassImplementingIHello) {
  const hldb::ClassDefn *const vhello = getClass("vhello");
  ASSERT_NE(vhello, nullptr);
  EXPECT_TRUE(vhello->getVirtual()) << "Sec 8.21: vhello is declared 'virtual class'";
  EXPECT_FALSE(vhello->getIsInterfaceClass()) << "vhello is a class, not an interface class";
  EXPECT_EQ(vhello->getExtends(), nullptr) << "vhello has no 'extends' clause";

  const hldb::Implements *const implements = vhello->getImplements();
  ASSERT_NE(implements, nullptr) << "Sec 8.26.2: vhello implements ihello";
  const hldb::RefTypespecCollection *const bases = implements->getClassTypespecs();
  ASSERT_NE(bases, nullptr);
  ASSERT_EQ(bases->size(), 1u);
  const hldb::ClassTypespec *const ihello = hldb::getActual<hldb::ClassTypespec>(bases->front());
  ASSERT_NE(ihello, nullptr);
  EXPECT_EQ(ihello->getDefName(), std::string_view("ihello"));
  EXPECT_EQ(ihello->getClassDefn(), getClass("ihello"));
}

// Lines 22-24: vhello implements hello.
TEST_F(PartialImplementationTest, VhelloImplementsHello) {
  checkVirtualVoidImplementation("vhello", "hello");
  const hldb::ClassDefn *const vhello = getClass("vhello");
  ASSERT_NE(vhello, nullptr);
  ASSERT_NE(vhello->getMethods(), nullptr);
  EXPECT_EQ(vhello->getMethods()->size(), 1u) << "vhello implements only hello";
}

// Line 25: Sec 8.26.7 -- the method vhello leaves unimplemented, world, is re-declared as a pure
// virtual prototype.
TEST_F(PartialImplementationTest, VhelloRedeclaresWorldPureVirtual) {
  const hldb::ClassDefn *const vhello = getClass("vhello");
  ASSERT_NE(vhello, nullptr);
  ASSERT_NE(vhello->getTaskFuncDecls(), nullptr);
  EXPECT_EQ(vhello->getTaskFuncDecls()->size(), 1u) << "vhello declares only the prototype world";
  checkPureVirtualVoidPrototype(vhello, "world");
  EXPECT_EQ(getImplementation("vhello", "world"), nullptr) << "Sec 8.21: vhello has no implementation of world";
}

// Line 28: 'class helloworld extends vhello;' -- a concrete class.
TEST_F(PartialImplementationTest, HelloworldExtendsVhello) {
  const hldb::ClassDefn *const helloworld = getClass("helloworld");
  ASSERT_NE(helloworld, nullptr);
  EXPECT_FALSE(helloworld->getVirtual()) << "helloworld is not declared 'virtual class'";
  EXPECT_FALSE(helloworld->getIsInterfaceClass());
  EXPECT_EQ(helloworld->getImplements(), nullptr) << "helloworld has no 'implements' clause";
  ASSERT_NE(helloworld->getExtends(), nullptr);
  ASSERT_NE(helloworld->getExtends()->getClassTypespecs(), nullptr);
  ASSERT_EQ(helloworld->getExtends()->getClassTypespecs()->size(), 1u) << "Sec 8.13: a class extends one class";
  EXPECT_EQ(hldb::getBaseClass(helloworld), getClass("vhello"));
}

// Lines 29-31: helloworld implements world, the method vhello left pure virtual.
TEST_F(PartialImplementationTest, HelloworldImplementsWorld) {
  checkVirtualVoidImplementation("helloworld", "world");
  const hldb::ClassDefn *const helloworld = getClass("helloworld");
  ASSERT_NE(helloworld, nullptr);
  ASSERT_NE(helloworld->getMethods(), nullptr);
  EXPECT_EQ(helloworld->getMethods()->size(), 1u) << "helloworld implements only world";
  EXPECT_TRUE(helloworld->getTaskFuncDecls() == nullptr || helloworld->getTaskFuncDecls()->empty())
      << "helloworld declares no prototype";
}

// Line 34: 'helloworld obj;'
TEST_F(PartialImplementationTest, ObjIsHelloworldHandle) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const obj = hldb::findByName<hldb::Variable>("obj", top->getVariables());
  ASSERT_NE(obj, nullptr);
  const hldb::ClassTypespec *const typespec = hldb::getTypespec<hldb::ClassTypespec>(obj);
  ASSERT_NE(typespec, nullptr) << "obj is declared with a class type";
  EXPECT_EQ(typespec->getClassDefn(), getClass("helloworld"));
}

// Line 39: 'obj.hello();' calls the implementation helloworld inherits from vhello.
TEST_F(PartialImplementationTest, HelloCallBindsToVhelloHello) {
  const hldb::AnyCollection *const stmts = getInitialStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 3u);
  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(stmts->at(1));
  ASSERT_NE(call, nullptr) << "statement 2 is the method call 'obj.hello()'";
  EXPECT_EQ(call->getName(), std::string_view("hello"));
  ASSERT_NE(getImplementation("vhello", "hello"), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getImplementation("vhello", "hello"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("obj"));
}

// Line 40: 'obj.world();' calls helloworld's implementation.
TEST_F(PartialImplementationTest, WorldCallBindsToHelloworldWorld) {
  const hldb::AnyCollection *const stmts = getInitialStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_EQ(stmts->size(), 3u);
  const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(stmts->at(2));
  ASSERT_NE(call, nullptr) << "statement 3 is the method call 'obj.world()'";
  EXPECT_EQ(call->getName(), std::string_view("world"));
  ASSERT_NE(getImplementation("helloworld", "world"), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getImplementation("helloworld", "world"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("obj"));
}

TEST_F(PartialImplementationTest, CompilesWithoutErrors) {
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
