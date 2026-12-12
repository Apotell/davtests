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

// Source under test: tests/Google/chapter-8/8.17--constructor_const_arg.sv
//
//   module class_tb ();
//     class super_cls;
//       int s = 2;
//       function new(int def = 3);
//         s = def;
//       endfunction
//     endclass
//     class test_cls extends super_cls(5);
//       int a;
//       function new(int def = 42);
//         a = def;
//       endfunction
//     endclass
//
//     test_cls test_obj;
//
//     initial begin
//       test_obj = new(37);
//
//       $display(test_obj.a);
//       $display(test_obj.s);
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.17 "Chaining constructors": the arguments of the base
// class constructor can be given in the extends clause ("class EtherPacket
// extends Packet(5);"), in which case the derived constructor does not call
// super.new() itself. Sec 8.13 (inheritance), Sec 8.7 (constructors, default
// argument values per Sec 13.5.3).
//
// Checked:
//   - Module class_tb declares the classes super_cls and test_cls and the
//     variable test_obj, typed test_cls.
//   - super_cls: property s (int, initializer 2) and a constructor new with
//     one input argument def (int, default 3) whose body assigns def to s.
//   - test_cls: extends super_cls (Sec 8.13); the extends clause carries
//     exactly one argument, the constant 5 (Sec 8.17).
//   - test_cls: property a (int, no initializer) and a constructor new with
//     one input argument def (int, default 42) whose body is only "a = def;"
//     (no explicit super.new call, since the extends clause supplies the
//     base constructor arguments).
//   - "test_obj = new(37);" calls test_cls's constructor with the argument 37.
//   - "test_obj.a" and "test_obj.s" resolve to test_cls's own property a and
//     to the inherited property s of super_cls.
//   - The file is legal: it compiles without errors.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class ClassConstructorConstArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.17--constructor_const_arg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  static const hldb::ClassDefn *getClass(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, top->getClassDefns());
  }

  static const hldb::ClassDefn *getSuperCls() { return getClass("super_cls"); }
  static const hldb::ClassDefn *getTestCls() { return getClass("test_cls"); }

  static const hldb::Variable *getProperty(const hldb::ClassDefn *cls, std::string_view name) {
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, cls->getVariables());
  }

  static const hldb::Function *getConstructor(const hldb::ClassDefn *cls) {
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Function>("new", cls->getMethods());
  }

  static const hldb::Variable *getTestObj() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>("test_obj", top->getVariables());
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *const process : *top->getProcesses()) {
      if (process->getAnyType() == hldb::AnyType::Initial) return process->getStmt<hldb::Begin>();
    }
    return nullptr;
  }

  // The only statement of a function body: the body itself, or the single
  // statement of a begin-end block around it.
  static const hldb::Any *getSingleBodyStmt(const hldb::Function *fn) {
    if (fn == nullptr) return nullptr;
    if (const hldb::Begin *const block = fn->getStmt<hldb::Begin>()) {
      if ((block->getStmts() == nullptr) || (block->getStmts()->size() != 1)) return nullptr;
      return block->getStmts()->front();
    }
    return fn->getStmt();
  }

  // Checks that a constructor is "function new(int def = <defaultValue>);".
  static void expectConstructorSignature(const hldb::ClassDefn *cls, std::string_view defaultValue) {
    const hldb::Function *const ctor = getConstructor(cls);
    ASSERT_NE(ctor, nullptr) << "Sec 8.7: the class declares a constructor 'new'";
    EXPECT_TRUE(ctor->getMethod()) << "Sec 8.7: 'new' is declared in the class body";
    ASSERT_NE(ctor->getReturn(), nullptr);
    const hldb::ClassTypespec *const ret = ctor->getReturn()->getActual<hldb::ClassTypespec>();
    ASSERT_NE(ret, nullptr) << "Sec 8.7: the constructor returns an object of its own class";
    EXPECT_EQ(ret->getClassDefn(), cls);

    ASSERT_NE(ctor->getIODecls(), nullptr);
    ASSERT_EQ(ctor->getIODecls()->size(), 1u) << "'new(int def = ...)' has one argument";
    const hldb::IODecl *const def = ctor->getIODecls()->at(0);
    EXPECT_EQ(def->getName(), std::string_view("def"));
    EXPECT_EQ(def->getDirection(), vpiInput) << "Sec 13.3: an argument with no direction is an input";
    ASSERT_NE(def->getTypespec(), nullptr);
    EXPECT_NE(def->getTypespec()->getActual<hldb::IntTypespec>(), nullptr) << "'def' is declared int";
    const hldb::Constant *const value = def->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << "Sec 13.5.3: 'def' has a default value";
    EXPECT_EQ(value->getDecompile(), defaultValue);
  }

  // Checks that a constructor's body is only "<property> = def;".
  static void expectConstructorAssignsDef(const hldb::ClassDefn *cls, std::string_view property) {
    const hldb::Function *const ctor = getConstructor(cls);
    ASSERT_NE(ctor, nullptr);
    const hldb::Any *const stmt = getSingleBodyStmt(ctor);
    ASSERT_NE(stmt, nullptr) << "the constructor body holds exactly one statement";
    ASSERT_EQ(stmt->getAnyType(), hldb::AnyType::Assignment) << "'" << property << " = def;'";
    const hldb::Assignment *const assign = any_cast<hldb::Assignment>(stmt);
    EXPECT_TRUE(assign->getBlocking());
    const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
    ASSERT_NE(lhs, nullptr);
    EXPECT_EQ(lhs->getName(), property);
    EXPECT_EQ(lhs->getActual(), getProperty(cls, property));
    const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
    ASSERT_NE(rhs, nullptr);
    EXPECT_EQ(rhs->getName(), std::string_view("def"));
    ASSERT_NE(rhs->getActual(), nullptr) << "'def' is the constructor's argument";
    EXPECT_EQ(rhs->getActual()->getParent(), ctor) << "'def' is the constructor's argument";
  }

  // Checks that stmt[index] is "$display(test_obj.<member>);" and that the
  // member resolves to `property`.
  static void expectDisplayOfMember(size_t index, std::string_view member, const hldb::Variable *property) {
    const hldb::Begin *const begin = getInitialBegin();
    ASSERT_NE(begin, nullptr);
    ASSERT_NE(begin->getStmts(), nullptr);
    ASSERT_GT(begin->getStmts()->size(), index);
    const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(index));
    ASSERT_NE(display, nullptr) << "stmt[" << index << "] is a $display call";
    EXPECT_EQ(display->getName(), std::string_view("$display"));
    ASSERT_NE(display->getArguments(), nullptr);
    ASSERT_EQ(display->getArguments()->size(), 1u);
    const hldb::RefObj *const path = display->getArguments()->at(0)->getHighConn<hldb::RefObj>();
    ASSERT_NE(path, nullptr) << "'test_obj." << member << "' is a reference";
    ASSERT_NE(path->getPathElems(), nullptr);
    ASSERT_EQ(path->getPathElems()->size(), 2u);
    const hldb::RefObj *const handle = any_cast<hldb::RefObj>(path->getPathElems()->at(0));
    ASSERT_NE(handle, nullptr);
    EXPECT_EQ(handle->getName(), std::string_view("test_obj"));
    EXPECT_EQ(handle->getActual(), getTestObj());
    const hldb::RefObj *const memberRef = any_cast<hldb::RefObj>(path->getPathElems()->at(1));
    ASSERT_NE(memberRef, nullptr);
    EXPECT_EQ(memberRef->getName(), member);
    ASSERT_NE(property, nullptr);
    EXPECT_EQ(memberRef->getActual(), property);
  }
};

// --- module ------------------------------------------------------------------

TEST_F(ClassConstructorConstArgTest, ModuleDeclaresTwoClasses) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getClassDefns(), nullptr);
  EXPECT_EQ(top->getClassDefns()->size(), 2u);
  EXPECT_NE(getSuperCls(), nullptr);
  EXPECT_NE(getTestCls(), nullptr);
}

TEST_F(ClassConstructorConstArgTest, VariableTestObjIsTypedTestCls) {
  const hldb::Variable *const testObj = getTestObj();
  ASSERT_NE(testObj, nullptr);
  ASSERT_NE(testObj->getTypespec(), nullptr);
  const hldb::ClassTypespec *const ct = testObj->getTypespec()->getActual<hldb::ClassTypespec>();
  ASSERT_NE(ct, nullptr) << "'test_cls test_obj;' declares a class handle";
  EXPECT_EQ(ct->getClassDefn(), getTestCls());
}

// --- class super_cls -----------------------------------------------------------

TEST_F(ClassConstructorConstArgTest, SuperClsHasPropertySWithInitializerTwo) {
  const hldb::ClassDefn *const cls = getSuperCls();
  ASSERT_NE(cls, nullptr);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: super_cls has no extends clause";
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 1u);
  const hldb::Variable *const s = getProperty(cls, "s");
  ASSERT_NE(s, nullptr);
  ASSERT_NE(s->getTypespec(), nullptr);
  EXPECT_NE(s->getTypespec()->getActual<hldb::IntTypespec>(), nullptr) << "'s' is declared int";
  const hldb::Constant *const init = s->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr) << "'int s = 2;' has an initializer";
  EXPECT_EQ(init->getDecompile(), std::string_view("2"));
}

TEST_F(ClassConstructorConstArgTest, SuperClsConstructorTakesDefDefaultingToThree) {
  expectConstructorSignature(getSuperCls(), "3");
}

TEST_F(ClassConstructorConstArgTest, SuperClsConstructorAssignsDefToS) {
  expectConstructorAssignsDef(getSuperCls(), "s");
}

// --- class test_cls ------------------------------------------------------------

TEST_F(ClassConstructorConstArgTest, TestClsExtendsSuperCls) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  const hldb::Extends *const ext = cls->getExtends();
  ASSERT_NE(ext, nullptr) << "Sec 8.13: 'class test_cls extends super_cls(5)' has an extends clause";
  ASSERT_NE(ext->getClassTypespecs(), nullptr);
  ASSERT_EQ(ext->getClassTypespecs()->size(), 1u) << "Sec 8.13: a class extends a single base class";
  EXPECT_EQ(hldb::getBaseClass(cls), getSuperCls());
}

// The crux of this file: the extends clause carries the base constructor's
// argument list, "(5)".
TEST_F(ClassConstructorConstArgTest, ExtendsClausePassesFiveToBaseConstructor) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  const hldb::Extends *const ext = cls->getExtends();
  ASSERT_NE(ext, nullptr);
  ASSERT_NE(ext->getArguments(), nullptr) << "Sec 8.17: 'extends super_cls(5)' passes arguments to super_cls::new";
  ASSERT_EQ(ext->getArguments()->size(), 1u) << "Sec 8.17: one argument is written";
  const hldb::NamedArgument *const arg = ext->getArguments()->at(0);
  ASSERT_NE(arg, nullptr);
  const hldb::Constant *const five = arg->getHighConn<hldb::Constant>();
  ASSERT_NE(five, nullptr) << "Sec 8.17: the argument is the constant 5";
  EXPECT_EQ(five->getDecompile(), std::string_view("5"));
}

TEST_F(ClassConstructorConstArgTest, TestClsHasPropertyAWithoutInitializer) {
  const hldb::ClassDefn *const cls = getTestCls();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getVariables(), nullptr);
  EXPECT_EQ(cls->getVariables()->size(), 1u) << "test_cls declares only 'a'; 's' is inherited, not redeclared";
  const hldb::Variable *const a = getProperty(cls, "a");
  ASSERT_NE(a, nullptr);
  ASSERT_NE(a->getTypespec(), nullptr);
  EXPECT_NE(a->getTypespec()->getActual<hldb::IntTypespec>(), nullptr) << "'a' is declared int";
  EXPECT_EQ(a->getExpr(), nullptr) << "'int a;' has no initializer";
}

TEST_F(ClassConstructorConstArgTest, TestClsConstructorTakesDefDefaultingToFortyTwo) {
  expectConstructorSignature(getTestCls(), "42");
}

// Sec 8.17: with the base constructor arguments in the extends clause, the
// derived constructor does not call super.new(); its body is only "a = def;".
TEST_F(ClassConstructorConstArgTest, TestClsConstructorOnlyAssignsDefToA) {
  expectConstructorAssignsDef(getTestCls(), "a");
}

TEST_F(ClassConstructorConstArgTest, ConstructorsAreDistinct) {
  const hldb::Function *const superNew = getConstructor(getSuperCls());
  const hldb::Function *const testNew = getConstructor(getTestCls());
  ASSERT_NE(superNew, nullptr);
  ASSERT_NE(testNew, nullptr);
  EXPECT_NE(superNew, testNew);
}

// --- initial block ---------------------------------------------------------------

TEST_F(ClassConstructorConstArgTest, InitialBlockHasThreeStatements) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  EXPECT_EQ(begin->getStmts()->size(), 3u);
}

TEST_F(ClassConstructorConstArgTest, FirstStmtConstructsTestObjWithThirtySeven) {
  const hldb::Begin *const begin = getInitialBegin();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_GT(begin->getStmts()->size(), 0u);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(begin->getStmts()->at(0));
  ASSERT_NE(assign, nullptr) << "stmt[0] is 'test_obj = new(37);'";
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr);
  EXPECT_EQ(lhs->getActual(), getTestObj());
  const hldb::MethodFuncCall *const call = assign->getRhs<hldb::MethodFuncCall>();
  ASSERT_NE(call, nullptr) << "Sec 8.7: 'new(37)' is a constructor call";
  EXPECT_EQ(call->getName(), std::string_view("new"));
  EXPECT_EQ(call->getTaskFunc(), getConstructor(getTestCls()))
      << "Sec 8.7: 'new' assigned to a test_cls handle calls test_cls's constructor";
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::Constant *const arg = call->getArguments()->at(0)->getHighConn<hldb::Constant>();
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(arg->getDecompile(), std::string_view("37"));
}

TEST_F(ClassConstructorConstArgTest, SecondStmtDisplaysOwnPropertyA) {
  expectDisplayOfMember(1, "a", getProperty(getTestCls(), "a"));
}

TEST_F(ClassConstructorConstArgTest, ThirdStmtDisplaysInheritedPropertyS) {
  expectDisplayOfMember(2, "s", getProperty(getSuperCls(), "s"));
}

// --- diagnostics -------------------------------------------------------------------

TEST_F(ClassConstructorConstArgTest, CompilesWithoutErrors) {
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
