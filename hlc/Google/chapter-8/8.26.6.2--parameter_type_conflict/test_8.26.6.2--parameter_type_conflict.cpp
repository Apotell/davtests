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

// Tests for 8.26.6.2--parameter_type_conflict.sv (tags: 8.26.6.2)
//   15  module class_tb ();
//   16    interface class ic1#(type T = logic);
//   17      pure virtual function void fn1(T a);
//   18    endclass
//   20    interface class ic2#(type T = logic);
//   21      pure virtual function void fn2(T a);
//   22    endclass
//   24    interface class ic3#(type TYPE = logic) extends ic1#(TYPE), ic2#(TYPE);
//   25      typedef TYPE T;
//   26    endclass
//   27  endmodule
//
// IEEE 1800-2023 Sec 8.26.3 (type access), 8.26.6.2 (parameter and type declaration conflicts):
// an interface class inherits the parameters and type declarations of the interface classes it
// extends, so ic3 inherits a type T from both ic1 and ic2. Such a conflict shall be resolved by a
// declaration of the same name in the subclass; 'typedef TYPE T;' in ic3 does that, so the file is
// legal. Sec 8.26.3: an interface class may extend several interface classes.
//
// Checked:
//   - ic1 and ic2 are interface classes with one type parameter T (default logic) and one pure
//     virtual prototype (fn1, fn2) returning void, whose single input argument a has type T.
//   - ic3 is an interface class with one type parameter TYPE (default logic); it extends
//     ic1#(TYPE) then ic2#(TYPE), in source order, each override binding the base's T to ic3's
//     TYPE; it implements nothing and declares no method.
//   - ic3 declares the typedef T, an alias of its own parameter TYPE.
//   - The file compiles without errors.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function_decl.h>
#include <hldb/io_decl.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/param_assign.h>
#include <hldb/ref_typespec.h>
#include <hldb/type_parameter.h>
#include <hldb/typedef.h>
#include <hldb/void_typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class ParameterTypeConflictTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.26.6.2--parameter_type_conflict.hlc"}); }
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

  // Checks 'interface class <className>#(type T = logic); pure virtual function void <fnName>(T a);'
  static void checkBase(std::string_view className, std::string_view fnName) {
    const hldb::ClassDefn *const base = getClass(className);
    ASSERT_NE(base, nullptr) << "interface class '" << className << "' not found";
    EXPECT_TRUE(base->getIsInterfaceClass()) << "Sec 8.26: " << className << " is declared 'interface class'";
    EXPECT_EQ(base->getExtends(), nullptr);
    EXPECT_EQ(base->getImplements(), nullptr);

    ASSERT_NE(base->getParameters(), nullptr);
    EXPECT_EQ(base->getParameters()->size(), 1u);
    const hldb::TypeParameter *const t = hldb::findByName<hldb::TypeParameter>("T", base->getParameters());
    ASSERT_NE(t, nullptr) << className << " declares the type parameter T";
    ASSERT_NE(t->getExpr(), nullptr) << "T has the default type logic";
    EXPECT_NE(t->getExpr()->getActual<hldb::LogicTypespec>(), nullptr) << "T defaults to logic";

    ASSERT_NE(base->getTaskFuncDecls(), nullptr);
    EXPECT_EQ(base->getTaskFuncDecls()->size(), 1u);
    const hldb::FunctionDecl *const fn = hldb::findByName<hldb::FunctionDecl>(fnName, base->getTaskFuncDecls());
    ASSERT_NE(fn, nullptr) << className << " declares the prototype " << fnName;
    EXPECT_TRUE(fn->getVirtual());
    EXPECT_TRUE(fn->getPure());
    ASSERT_NE(fn->getReturn(), nullptr);
    ASSERT_NE(fn->getReturn()->getActual(), nullptr);
    EXPECT_EQ(fn->getReturn()->getActual()->getAnyType(), hldb::AnyType::VoidTypespec);

    ASSERT_NE(fn->getIODecls(), nullptr);
    ASSERT_EQ(fn->getIODecls()->size(), 1u);
    const hldb::IODecl *const a = fn->getIODecls()->at(0);
    EXPECT_EQ(a->getName(), std::string_view("a"));
    EXPECT_EQ(a->getDirection(), vpiInput) << "Sec 13.4: the default argument direction is input";
    ASSERT_NE(a->getTypespec(), nullptr);
    EXPECT_EQ(a->getTypespec()->getActual(), t) << "argument a is declared with the class's type parameter T";
  }
};

TEST_F(ParameterTypeConflictTest, ModuleExists) { EXPECT_NE(getTop(), nullptr); }

TEST_F(ParameterTypeConflictTest, Ic1HasTypeParameterTAndFn1) { checkBase("ic1", "fn1"); }

TEST_F(ParameterTypeConflictTest, Ic2HasTypeParameterTAndFn2) { checkBase("ic2", "fn2"); }

// Line 24: 'interface class ic3#(type TYPE = logic) ...'
TEST_F(ParameterTypeConflictTest, Ic3IsInterfaceClassWithTypeParameter) {
  const hldb::ClassDefn *const ic3 = getClass("ic3");
  ASSERT_NE(ic3, nullptr);
  EXPECT_TRUE(ic3->getIsInterfaceClass()) << "Sec 8.26: ic3 is declared 'interface class'";
  EXPECT_EQ(ic3->getImplements(), nullptr) << "Sec 8.26.2: an interface class implements nothing";
  EXPECT_TRUE(ic3->getTaskFuncDecls() == nullptr || ic3->getTaskFuncDecls()->empty()) << "ic3 declares no method";
  EXPECT_TRUE(ic3->getMethods() == nullptr || ic3->getMethods()->empty()) << "ic3 declares no method";

  ASSERT_NE(ic3->getParameters(), nullptr);
  EXPECT_EQ(ic3->getParameters()->size(), 1u);
  const hldb::TypeParameter *const type = hldb::findByName<hldb::TypeParameter>("TYPE", ic3->getParameters());
  ASSERT_NE(type, nullptr);
  ASSERT_NE(type->getExpr(), nullptr);
  EXPECT_NE(type->getExpr()->getActual<hldb::LogicTypespec>(), nullptr) << "TYPE defaults to logic";
}

// Line 24: '... extends ic1#(TYPE), ic2#(TYPE);' -- Sec 8.26.3 allows several bases; the list
// keeps the order written, and each override binds the base's T to ic3's TYPE.
TEST_F(ParameterTypeConflictTest, Ic3ExtendsIc1ThenIc2WithTypeOverride) {
  const hldb::ClassDefn *const ic3 = getClass("ic3");
  ASSERT_NE(ic3, nullptr);
  const hldb::TypeParameter *const type = hldb::findByName<hldb::TypeParameter>("TYPE", ic3->getParameters());
  ASSERT_NE(type, nullptr);

  const hldb::Extends *const extends = ic3->getExtends();
  ASSERT_NE(extends, nullptr) << "ic3 extends ic1 and ic2";
  const hldb::RefTypespecCollection *const bases = extends->getClassTypespecs();
  ASSERT_NE(bases, nullptr);
  ASSERT_EQ(bases->size(), 2u) << "Sec 8.26.3: ic3 extends two interface classes";

  const std::string_view expected[2] = {"ic1", "ic2"};
  for (size_t index = 0; index < 2; ++index) {
    const hldb::ClassTypespec *const typespec = hldb::getActual<hldb::ClassTypespec>(bases->at(index));
    ASSERT_NE(typespec, nullptr) << "base " << index << " is a class type";
    EXPECT_EQ(typespec->getDefName(), expected[index]);
    ASSERT_NE(typespec->getClassDefn(), nullptr);
    EXPECT_EQ(typespec->getClassDefn()->getDefName(), expected[index]);
    EXPECT_TRUE(typespec->getClassDefn()->getIsInterfaceClass())
        << "Sec 8.26.3: an interface class extends only interface classes";

    const hldb::ParamAssign *const assign = hldb::findByName<hldb::ParamAssign>("T", typespec->getParamAssigns());
    ASSERT_NE(assign, nullptr) << expected[index] << "#(TYPE) overrides the base's parameter T";
    EXPECT_EQ(hldb::getActual<hldb::TypeParameter>(assign->getRhs()), type)
        << expected[index] << "#(TYPE): the override value is ic3's type parameter TYPE";
  }
}

// Line 25: 'typedef TYPE T;' resolves the conflict between the T inherited from ic1 and the T
// inherited from ic2 (Sec 8.26.6.2).
TEST_F(ParameterTypeConflictTest, Ic3DeclaresTypedefTAliasingTYPE) {
  const hldb::ClassDefn *const ic3 = getClass("ic3");
  ASSERT_NE(ic3, nullptr);
  const hldb::Typedef *const t = hldb::findByName<hldb::Typedef>("T", ic3->getTypedefs());
  ASSERT_NE(t, nullptr) << "ic3 declares 'typedef TYPE T;'";
  ASSERT_NE(t->getAlias(), nullptr);
  EXPECT_EQ(t->getAlias()->getActual(), hldb::findByName<hldb::TypeParameter>("TYPE", ic3->getParameters()))
      << "T is an alias of ic3's type parameter TYPE";
}

TEST_F(ParameterTypeConflictTest, CompilesWithoutErrors) {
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
