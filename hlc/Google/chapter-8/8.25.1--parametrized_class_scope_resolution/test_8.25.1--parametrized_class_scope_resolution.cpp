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

// Tests for 8.25.1--parametrized_class_scope_resolution.sv (tags: 8.25.1)
//   module class_tb ();
//
//     class par_cls #(int a = 25);
//       parameter int b = 23;
//     endclass
//
//     par_cls #(15) inst;
//
//     initial begin
//       inst = new;
//
//       $display(par_cls#()::b);
//     end
//   endmodule
//
// IEEE 1800-2023 Sec 8.25.1 (Class scope resolution operator for parameterized classes): outside
// its own declaration, the scope prefix of a parameterized class names a specialization; 'par_cls#()'
// is the default specialization, with a = 25, so 'par_cls#()::b' is the 'b' of that specialization.
// Sec 6.20.1: in a class with a parameter port list, 'parameter' in the class body declares a local
// parameter. Sec 8.25: 'par_cls #(15)' is the specialization with a = 15.
//
// Checked:
//   - the par_cls definition: not a specialization; 'a' is an overridable parameter with value 25;
//     'b' is a local parameter with value 23
//   - 'inst' is typed by 'par_cls #(15)': its class type assigns 15 to 'a' and names a
//     specialization of par_cls, specialized from the definition, with a = 15 and b = 23
//   - '$display(par_cls#()::b)': its one argument is a reference to the parameter 'b' of the
//     default specialization (the par_cls class with a = 25), whose scope prefix names that class
//   - the file compiles without errors

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/param_assign.h>
#include <hldb/parameter.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sys_task_call.h>
#include <hldb/variable.h>

namespace hlc {

class ParametrizedClassScopeResolutionTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.25.1--parametrized_class_scope_resolution.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() {
    return hldb::findByDefName<hldb::Module>("class_tb", m_design->getAllModules());
  }

  // The par_cls definition itself (findByDefName skips specializations).
  static const hldb::ClassDefn *getParCls() {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("par_cls", top->getClassDefns());
  }

  static const hldb::ClassTypespec *getInstTypespec() {
    const hldb::Module *const top = getTop();
    if (top == nullptr) return nullptr;
    return hldb::getTypespec<hldb::ClassTypespec>(hldb::findByName<hldb::Variable>("inst", top->getVariables()));
  }

  static const hldb::Begin *getInitialBegin() {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getProcesses() == nullptr) || (top->getProcesses()->size() != 1)) return nullptr;
    const hldb::Initial *const init = any_cast<hldb::Initial>(top->getProcesses()->at(0));
    return (init == nullptr) ? nullptr : init->getStmt<hldb::Begin>();
  }

  static const hldb::Parameter *getParameter(const hldb::ClassDefn *cls, std::string_view name) {
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, cls->getParameters());
  }

  // Checks parameter `name` of `cls` has the constant value `value` and the given localparam flag.
  static void checkParameter(const hldb::ClassDefn *cls, std::string_view name, std::string_view value,
                             bool localParam) {
    ASSERT_NE(cls, nullptr);
    const hldb::Parameter *const param = getParameter(cls, name);
    ASSERT_NE(param, nullptr) << "parameter '" << name << "' not found";
    EXPECT_EQ(param->getLocalParam(), localParam)
        << "'" << name << "' is " << (localParam ? "declared in the class body (Sec 6.20.1)" : "a class parameter");
    const hldb::Constant *const expr = param->getExpr<hldb::Constant>();
    ASSERT_NE(expr, nullptr);
    EXPECT_EQ(expr->getDecompile(), value);
  }

  // The '$display(par_cls#()::b)' argument.
  static const hldb::RefObj *getDisplayedRef() {
    const hldb::Begin *const begin = getInitialBegin();
    if ((begin == nullptr) || (begin->getStmts() == nullptr) || (begin->getStmts()->size() != 2)) return nullptr;
    const hldb::SysTaskCall *const display = any_cast<hldb::SysTaskCall>(begin->getStmts()->at(1));
    if ((display == nullptr) || (display->getArguments() == nullptr) || (display->getArguments()->size() != 1)) {
      return nullptr;
    }
    return display->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  }
};

TEST_F(ParametrizedClassScopeResolutionTest, ParClsDefinition) {
  const hldb::ClassDefn *const cls = getParCls();
  ASSERT_NE(cls, nullptr);
  EXPECT_FALSE(cls->getIsSpecialization());
  EXPECT_EQ(cls->getSpecializedFrom(), nullptr);
  checkParameter(cls, "a", std::string_view("25"), false);
  checkParameter(cls, "b", std::string_view("23"), true);
}

TEST_F(ParametrizedClassScopeResolutionTest, InstTypeIsSpecializationWithAFifteen) {
  const hldb::ClassTypespec *const ct = getInstTypespec();
  ASSERT_NE(ct, nullptr) << "'inst' is declared with the class type 'par_cls #(15)'";
  EXPECT_EQ(ct->getDefName(), std::string_view("par_cls"));
  ASSERT_NE(ct->getParamAssigns(), nullptr);
  ASSERT_EQ(ct->getParamAssigns()->size(), 1u);
  const hldb::ParamAssign *const pa = hldb::findByName<hldb::ParamAssign>("a", ct->getParamAssigns());
  ASSERT_NE(pa, nullptr);
  ASSERT_NE(pa->getRhs<hldb::Constant>(), nullptr);
  EXPECT_EQ(pa->getRhs<hldb::Constant>()->getDecompile(), std::string_view("15"));

  const hldb::ClassDefn *const spec = ct->getClassDefn();
  ASSERT_NE(spec, nullptr);
  EXPECT_EQ(spec->getDefName(), std::string_view("par_cls"));
  EXPECT_TRUE(spec->getIsSpecialization()) << "'par_cls #(15)' differs from the default a = 25 (Sec 8.25)";
  EXPECT_EQ(spec->getSpecializedFrom(), getParCls());
  checkParameter(spec, "a", std::string_view("15"), false);
  checkParameter(spec, "b", std::string_view("23"), true);
}

TEST_F(ParametrizedClassScopeResolutionTest, DisplayArgumentIsDefaultSpecializationB) {
  const hldb::RefObj *const ref = getDisplayedRef();
  ASSERT_NE(ref, nullptr) << "statement 1 should be '$display(par_cls#()::b)' with a reference as its argument";
  ASSERT_NE(ref->getActual(), nullptr) << "'par_cls#()::b' should bind";
  ASSERT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::Parameter);
  const hldb::Parameter *const b = ref->getActual<hldb::Parameter>();
  EXPECT_EQ(b->getName(), std::string_view("b"));

  const hldb::ClassDefn *const owner = b->getParent<hldb::ClassDefn>();
  ASSERT_NE(owner, nullptr) << "'b' is a parameter of a par_cls class";
  EXPECT_EQ(owner->getDefName(), std::string_view("par_cls"));
  checkParameter(owner, "a", std::string_view("25"), false);
  EXPECT_NE(b, getParameter((getInstTypespec() == nullptr) ? nullptr : getInstTypespec()->getClassDefn(), "b"))
      << "'par_cls#()' is the default specialization (a = 25), not the 'par_cls #(15)' of 'inst' (Sec 8.25.1)";
}

TEST_F(ParametrizedClassScopeResolutionTest, DisplayArgumentPrefixNamesDefaultSpecialization) {
  const hldb::RefObj *const ref = getDisplayedRef();
  ASSERT_NE(ref, nullptr);
  ASSERT_NE(ref->getPathElems(), nullptr) << "'par_cls#()::b' is a scoped name with a class scope prefix";
  ASSERT_EQ(ref->getPathElems()->size(), 2u);
  const hldb::ClassDefn *const prefix = hldb::getReferenced<hldb::ClassDefn>(ref->getPathElems()->at(0));
  ASSERT_NE(prefix, nullptr) << "the scope prefix 'par_cls#()' names a class";
  EXPECT_EQ(prefix->getDefName(), std::string_view("par_cls"));
  checkParameter(prefix, "a", std::string_view("25"), false);
  EXPECT_EQ(hldb::getReferenced(ref->getPathElems()->at(1)), ref->getActual());
}

TEST_F(ParametrizedClassScopeResolutionTest, CompilerReportsNoErrors) {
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
