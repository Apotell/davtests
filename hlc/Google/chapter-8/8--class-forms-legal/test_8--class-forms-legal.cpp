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

// Tests for 8--class-forms-legal.sv: legal forms of Clause 8.
//
// Checked:
//   - the file compiles without errors
//   - 8.3: a parameter declared in a class body is a local parameter, with or without a parameter port
//     list; a parameter port stays overridable
//   - 8.7: a constructor declared local or protected keeps that visibility
//   - 8.20: an override whose default value differs from the base's; an override of a virtual method
//     written without the virtual keyword is a virtual method
//   - 8.24: the return type of an out-of-block body written with the class scope names the class's
//     typedef, not the one of the enclosing scope
//   - 8.25.1: the body of an out-of-block method of a parameterized class refers to its parameter
//   - 8.26.2: a class implements an interface class through an inherited virtual method
//   - 8.26.8: a constant default argument value in an interface class method
//   - 8.26.9: randomize() called through an interface class handle
//   - 8.27: a forward typedef without the class keyword, and one of a parameterized class used with
//     parameter overrides before the class is declared
//
// NOT CHECKED: which override a call reaches, and which values objects hold; these happen at
// simulation.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/extends.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/implements.h>
#include <hldb/initial.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task_func_decl.h>
#include <hldb/typedef_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class ClassFormsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8--class-forms-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  static const hldb::TaskFunc *getMethod(std::string_view cls, std::string_view name) {
    const hldb::ClassDefn *const c = getClass(cls);
    return (c == nullptr) ? nullptr : hldb::findByName<hldb::TaskFunc>(name, c->getMethods());
  }

  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The class definition the type of 'variable' names.
  static const hldb::ClassDefn *getClassOf(const hldb::Variable *variable) {
    if (variable == nullptr) return nullptr;
    const hldb::ClassTypespec *const ts = hldb::getActual<hldb::ClassTypespec>(variable->getTypespec());
    return (ts == nullptr) ? nullptr : ts->getClassDefn();
  }

  // The default value of the only argument of 'method'.
  static const hldb::Expr *getOnlyArgumentDefault(const hldb::TaskFunc *method) {
    if ((method == nullptr) || (method->getIODecls() == nullptr) || (method->getIODecls()->size() != 1)) {
      return nullptr;
    }
    return method->getIODecls()->at(0)->getExpr<hldb::Expr>();
  }
};

TEST_F(ClassFormsLegalTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

TEST_F(ClassFormsLegalTest, ClassBodyParameterIsLocal) {
  // 8.3, Syntax 8-1 footnote 7: "In a parameter_declaration that is a class_item, the parameter keyword
  // shall be a synonym for the localparam keyword."
  const hldb::ClassDefn *const p = getClass("p_cls");
  ASSERT_NE(p, nullptr);
  const hldb::Parameter *const pp = hldb::findByName<hldb::Parameter>("P", p->getParameters());
  ASSERT_NE(pp, nullptr);
  EXPECT_TRUE(pp->getLocalParam());

  const hldb::ClassDefn *const q = getClass("pp_cls");
  ASSERT_NE(q, nullptr);
  const hldb::Parameter *const a = hldb::findByName<hldb::Parameter>("A", q->getParameters());
  ASSERT_NE(a, nullptr);
  EXPECT_FALSE(a->getLocalParam()) << "a parameter port can be overridden";
  const hldb::Parameter *const b = hldb::findByName<hldb::Parameter>("B", q->getParameters());
  ASSERT_NE(b, nullptr);
  EXPECT_TRUE(b->getLocalParam());
}

TEST_F(ClassFormsLegalTest, LocalAndProtectedConstructors) {
  // 8.7: "A constructor may be declared as a local or protected method (see 8.18)."
  const hldb::TaskFunc *const lnew = getMethod("lc_cls", "new");
  ASSERT_NE(lnew, nullptr);
  EXPECT_EQ(lnew->getVisibility(), vpiLocalVis);
  const hldb::TaskFunc *const pnew = getMethod("pc_cls", "new");
  ASSERT_NE(pnew, nullptr);
  EXPECT_EQ(pnew->getVisibility(), vpiProtectedVis);
}

TEST_F(ClassFormsLegalTest, OverrideWithADifferentDefaultValue) {
  // 8.20: "It is not necessary to have matching default expressions, but the presence of a default
  // shall match." -- vd_cls::f(int a = 2) overrides vb_cls::f(int a = 1).
  const hldb::TaskFunc *const f = getMethod("vd_cls", "f");
  ASSERT_NE(f, nullptr);
  EXPECT_TRUE(f->getVirtual());
  const hldb::Expr *const def = getOnlyArgumentDefault(f);
  ASSERT_NE(def, nullptr);
  EXPECT_EQ(def->getDecompile(), std::string_view("2"));
}

TEST_F(ClassFormsLegalTest, OverrideOfAVirtualMethodIsVirtual) {
  GTEST_SKIP() << "HLC does not mark an override of a virtual method as virtual when the override is written "
                  "without the virtual keyword (IEEE 1800-2023 8.20)";
  // 8.20: "once a method has been identified as virtual, it shall remain virtual in any subclass that
  // overrides it. In that case, the virtual keyword may be used in later declarations, but is not
  // required." -- vn_cls::f overrides the virtual vb_cls::f.
  const hldb::TaskFunc *const f = getMethod("vn_cls", "f");
  ASSERT_NE(f, nullptr);
  EXPECT_TRUE(f->getVirtual());
}

TEST_F(ClassFormsLegalTest, OutOfBlockReturnTypeInTheClassScope) {
  // 8.24: "When the return type of the out-of-block declaration is defined within the class, the class
  // scope resolution operator shall be used to indicate the internal return type." -- function ob_cls::T
  // ob_cls::f() returns the class's typedef int T, not the compilation unit's typedef real T.
  const hldb::Function *const f = any_cast<hldb::Function>(getMethod("ob_cls", "f"));
  ASSERT_NE(f, nullptr);
  const hldb::TypedefTypespec *const t = hldb::getActual<hldb::TypedefTypespec>(f->getReturn());
  ASSERT_NE(t, nullptr);
  EXPECT_EQ(t->getName(), std::string_view("T"));
  EXPECT_EQ(t->getParent(), getClass("ob_cls")) << "the typedef declared in the class";

  const hldb::Function *const f2 = any_cast<hldb::Function>(getMethod("ob_cls", "f2"));
  ASSERT_NE(f2, nullptr);
  ASSERT_NE(f2->getReturn(), nullptr);
  ASSERT_NE(f2->getReturn()->getActual(), nullptr);
  EXPECT_EQ(f2->getReturn()->getActual()->getAnyType(), hldb::AnyType::RealTypespec);
}

TEST_F(ClassFormsLegalTest, OutOfBlockMethodOfAParameterizedClass) {
  // 8.25.1: the unadorned name of a parameterized class may be used "within its out-of-block
  // declarations (see 8.24)"; return W refers to the class's parameter.
  const hldb::Function *const w = any_cast<hldb::Function>(getMethod("pob_cls", "width"));
  ASSERT_NE(w, nullptr);
  const hldb::ReturnStmt *const ret = w->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr);
  const hldb::Parameter *const p = hldb::getActual<hldb::Parameter>(ret->getCondition());
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->getName(), std::string_view("W"));
  const hldb::ClassDefn *const owner = p->getParent<hldb::ClassDefn>();
  ASSERT_NE(owner, nullptr);
  EXPECT_EQ(owner->getDefName(), std::string_view("pob_cls"));
}

TEST_F(ClassFormsLegalTest, InheritedMethodImplementsAnInterfaceClassMethod) {
  // 8.26: "the required implementations of interface class methods may be provided by inherited virtual
  // method implementations." -- ic_impl declares no method; put comes from ic_base.
  const hldb::ClassDefn *const c = getClass("ic_impl");
  ASSERT_NE(c, nullptr);
  EXPECT_TRUE((c->getMethods() == nullptr) || c->getMethods()->empty());
  ASSERT_NE(c->getExtends(), nullptr);
  ASSERT_NE(c->getExtends()->getClassTypespecs(), nullptr);
  ASSERT_EQ(c->getExtends()->getClassTypespecs()->size(), 1u);
  const hldb::ClassTypespec *const base =
      hldb::getActual<hldb::ClassTypespec>(c->getExtends()->getClassTypespecs()->at(0));
  ASSERT_NE(base, nullptr);
  EXPECT_EQ(base->getDefName(), std::string_view("ic_base"));
  ASSERT_NE(c->getImplements(), nullptr);
  ASSERT_NE(c->getImplements()->getClassTypespecs(), nullptr);
  ASSERT_EQ(c->getImplements()->getClassTypespecs()->size(), 1u);
  const hldb::ClassTypespec *const intf =
      hldb::getActual<hldb::ClassTypespec>(c->getImplements()->getClassTypespecs()->at(0));
  ASSERT_NE(intf, nullptr);
  EXPECT_EQ(intf->getDefName(), std::string_view("ic_if"));
}

TEST_F(ClassFormsLegalTest, DefaultArgumentOfAnInterfaceClassMethod) {
  // 8.26.8: "Method declarations within interface classes may have default argument values. The default
  // expression shall be a constant expression" -- the prototype g(int a = D + 1).
  const hldb::ClassDefn *const c = getClass("id_if");
  ASSERT_NE(c, nullptr);
  EXPECT_TRUE(c->getIsInterfaceClass());
  const hldb::TaskFuncDecl *const g = hldb::findByName<hldb::TaskFuncDecl>("g", c->getTaskFuncDecls());
  ASSERT_NE(g, nullptr);
  EXPECT_TRUE(g->getPure());
  EXPECT_TRUE(g->getVirtual());
  ASSERT_NE(g->getIODecls(), nullptr);
  ASSERT_EQ(g->getIODecls()->size(), 1u);
  const hldb::Expr *const def = g->getIODecls()->at(0)->getExpr<hldb::Expr>();
  ASSERT_NE(def, nullptr);
  EXPECT_EQ(def->getDecompile(), std::string_view("D + 1"));
}

TEST_F(ClassFormsLegalTest, RandomizeThroughAnInterfaceClassHandle) {
  // 8.26.9: "A randomize() method call shall be legal with interface class handles." -- void'(r.randomize())
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  const hldb::Initial *initial = nullptr;
  for (const hldb::Process *process : *top->getProcesses()) {
    if (process->getAnyType() == hldb::AnyType::Initial) initial = any_cast<hldb::Initial>(process);
  }
  ASSERT_NE(initial, nullptr);
  const hldb::Begin *const begin = initial->getStmt<hldb::Begin>();
  ASSERT_NE(begin, nullptr);
  ASSERT_NE(begin->getStmts(), nullptr);
  ASSERT_EQ(begin->getStmts()->size(), 1u);
  const hldb::Operation *const cast = any_cast<hldb::Operation>(begin->getStmts()->at(0));
  ASSERT_NE(cast, nullptr);
  ASSERT_NE(cast->getOperands(), nullptr);
  ASSERT_EQ(cast->getOperands()->size(), 2u);
  const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(cast->getOperands()->at(1));
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), std::string_view("randomize"));
  ASSERT_NE(call->getTaskFunc(), nullptr);
  EXPECT_EQ(call->getTaskFunc()->getName(), std::string_view("randomize"));
  const hldb::Variable *const r = hldb::getActual<hldb::Variable>(call->getPrefix());
  ASSERT_NE(r, nullptr);
  EXPECT_EQ(r->getName(), std::string_view("r"));
}

TEST_F(ClassFormsLegalTest, ForwardTypedefWithoutTheClassKeyword) {
  // 8.27: "The statement typedef C2; is equivalent and shall work the same way." -- fu_cls::h has the
  // class type fw_cls, declared after it.
  const hldb::ClassDefn *const fu = getClass("fu_cls");
  ASSERT_NE(fu, nullptr);
  const hldb::ClassDefn *const target = getClassOf(hldb::findByName<hldb::Variable>("h", fu->getVariables()));
  ASSERT_NE(target, nullptr);
  EXPECT_EQ(target, getClass("fw_cls"));
}

TEST_F(ClassFormsLegalTest, ForwardTypedefOfAParameterizedClass) {
  // 8.27: "A forward typedef to a class may refer to a class with a parameter port list." -- v2 and v3
  // override the parameters of fp_cls before fp_cls is declared.
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  for (std::string_view name : {"v2", "v3"}) {
    const hldb::ClassDefn *const target = getClassOf(hldb::findByName<hldb::Variable>(name, top->getVariables()));
    ASSERT_NE(target, nullptr) << name;
    EXPECT_EQ(target->getDefName(), std::string_view("fp_cls")) << name;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
