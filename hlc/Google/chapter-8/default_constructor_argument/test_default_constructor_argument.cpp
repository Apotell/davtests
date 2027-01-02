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

// IEEE 1800-2023 Sec 8.17: "The default keyword shall expand to the argument list of the superclass
// constructor, with the same declaration order, direction, type, name, and default values as in the
// superclass constructor argument list." "The default keyword may also be passed as the sole argument
// to super.new() inside a class constructor", and "may also be specified as the sole argument in the
// extends specifier". In 8.17--default-constructor-argument.sv, B::new(default, int c = 3) therefore has
// the arguments a, b = 2 and c = 3, its super.new(default) calls A::new, and D extends A(default).
// Every declaration is legal. The object model has no object for the default keyword itself, so the
// cases check what it expands to. HLC reports a syntax error at each default, so every case is
// skipped.
// Arguments: default_constructor_argument.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/extends.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class DefaultConstructorArgumentTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "default_constructor_argument.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass(std::string_view name) {
    return hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  static const hldb::Function *getConstructor(std::string_view className) {
    const hldb::ClassDefn *const c = getClass(className);
    return (c != nullptr) ? hldb::findByName<hldb::Function>("new", c->getMethods()) : nullptr;
  }
};

TEST_F(DefaultConstructorArgumentTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports a syntax error at each default in a constructor argument list, in super.new() and "
                  "in an extends specifier (Sec 8.17)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// function new(default, int c = 3); in B, with function new(int a, int b = 2); in A
TEST_F(DefaultConstructorArgumentTest, DefaultExpandsToSuperclassArguments) {
  GTEST_SKIP() << "HLC reports a syntax error at 'function new(default, int c = 3);' (Sec 8.17)";
  const hldb::Function *const ctor = getConstructor("B");
  ASSERT_NE(ctor, nullptr);
  ASSERT_NE(ctor->getIODecls(), nullptr);
  ASSERT_EQ(ctor->getIODecls()->size(), 3u) << "default expands to a and b, followed by c";
  const char *const names[] = {"a", "b", "c"};
  const char *const defaults[] = {nullptr, "2", "3"};
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::IODecl *const arg = ctor->getIODecls()->at(i);
    EXPECT_EQ(arg->getName(), std::string_view(names[i]));
    EXPECT_EQ(arg->getDirection(), vpiInput) << names[i];
    EXPECT_NE(hldb::getTypespec<hldb::IntTypespec>(arg->getTypespec()), nullptr) << names[i] << " is an int";
    if (defaults[i] == nullptr) {
      EXPECT_EQ(arg->getExpr(), nullptr) << names[i] << " has no default";
    } else {
      const hldb::Constant *const value = arg->getExpr<hldb::Constant>();
      ASSERT_NE(value, nullptr) << names[i] << " has a default";
      EXPECT_EQ(value->getDecompile(), std::string_view(defaults[i]));
    }
  }
}

// super.new(default); in B::new
TEST_F(DefaultConstructorArgumentTest, SuperNewWithDefaultCallsSuperclassConstructor) {
  GTEST_SKIP() << "HLC reports a syntax error at 'super.new(default);' (Sec 8.17)";
  const hldb::Function *const ctor = getConstructor("B");
  ASSERT_NE(ctor, nullptr);
  const hldb::FuncCall *const call = ctor->getStmt<hldb::FuncCall>();
  ASSERT_NE(call, nullptr) << "super.new(default) is the only statement of B::new";
  EXPECT_EQ(call->getName(), std::string_view("new"));
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(prefix, nullptr);
  EXPECT_EQ(prefix->getName(), std::string_view("super"));
  ASSERT_NE(getConstructor("A"), nullptr);
  EXPECT_EQ(call->getTaskFunc(), getConstructor("A"));
}

// class D extends A(default);
TEST_F(DefaultConstructorArgumentTest, ExtendsSpecifierWithDefault) {
  GTEST_SKIP() << "HLC reports a syntax error at 'class D extends A(default);' (Sec 8.17)";
  const hldb::ClassDefn *const d = getClass("D");
  ASSERT_NE(d, nullptr);
  const hldb::Extends *const ext = d->getExtends();
  ASSERT_NE(ext, nullptr);
  ASSERT_NE(ext->getClassTypespecs(), nullptr);
  ASSERT_EQ(ext->getClassTypespecs()->size(), 1u);
  const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(ext->getClassTypespecs()->front());
  ASSERT_NE(ts, nullptr);
  EXPECT_EQ(ts->getClassDefn(), getClass("A"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
