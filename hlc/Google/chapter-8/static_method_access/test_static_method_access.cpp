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

// IEEE 1800-2023 Sec 8.10: "A static method has no access to non-static members (class properties
// or methods), but it can directly access static class properties or call static methods of the
// same class. Access to non-static members or to the special this handle within the body of a
// static method is illegal." A static method is not a method with static lifetime: "static task
// t1()" is a static method with automatic lifetime. Sec 8.24: the static qualifier of an extern
// method is written on its prototype; its out-of-block body (C::g, line 50) is a static method too.
// In the static method f: x (40), the inherited b (41), nm() (42), this (43) and the event e (44)
// are illegal; sx, sb and sm() (38-39) are legal. x in C::g (51) is illegal, x in the non-static
// C::h (55) is legal.
// Sec 8.7: "A constructor shall not be declared as a static ... or virtual method" (Q1, Q2). Sec 8.10:
// "Static methods cannot be virtual" (Q3::vs). Sec 8.11: this is used only within non-static methods,
// constraints, inline constraints and covergroups, so not in a static property's initializer (Q3::s).
// Sec 8.19: "an instance constant cannot be declared static" (consts::k); consts::g and consts::i are
// legal.
// Arguments: static_method_access.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/function_decl.h>
#include <hldb/module.h>
#include <hldb/task.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class StaticMethodAccessTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "static_method_access.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getC() {
    const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    return (top != nullptr) ? hldb::findByDefName<hldb::ClassDefn>("C", top->getClassDefns()) : nullptr;
  }

  static const hldb::TaskFunc *getMethod(std::string_view name) {
    const hldb::ClassDefn *const c = getC();
    return (c != nullptr) ? hldb::findByName<hldb::TaskFunc>(name, c->getMethods()) : nullptr;
  }
};

TEST_F(StaticMethodAccessTest, StaticMethodsAreMarked) {
  for (std::string_view name : {"sm", "f", "t1"}) {
    const hldb::TaskFunc *const method = getMethod(name);
    ASSERT_NE(method, nullptr) << "method '" << name << "' not found";
    EXPECT_TRUE(method->getMethod());
    EXPECT_TRUE(method->getStaticMethod()) << "8.10: '" << name << "' is declared with the static qualifier";
  }
}

TEST_F(StaticMethodAccessTest, NonStaticMethodsAreNotMarked) {
  for (std::string_view name : {"nm", "t3", "h"}) {
    const hldb::TaskFunc *const method = getMethod(name);
    ASSERT_NE(method, nullptr) << "method '" << name << "' not found";
    EXPECT_TRUE(method->getMethod());
    EXPECT_FALSE(method->getStaticMethod()) << "8.10: '" << name << "' has no static qualifier";
  }
}

TEST_F(StaticMethodAccessTest, StaticMethodHasAutomaticLifetime) {
  const hldb::TaskFunc *const t1 = getMethod("t1");
  ASSERT_NE(t1, nullptr);
  ASSERT_EQ(t1->getAnyType(), hldb::AnyType::Task);
  EXPECT_TRUE(t1->getAutomatic()) << "8.6, 8.10: the lifetime of a class method is automatic";
}

TEST_F(StaticMethodAccessTest, ExternPrototypeCarriesTheQualifier) {
  const hldb::ClassDefn *const c = getC();
  ASSERT_NE(c, nullptr);
  const hldb::FunctionDecl *const g = hldb::findByName<hldb::FunctionDecl>("g", c->getTaskFuncDecls());
  ASSERT_NE(g, nullptr);
  EXPECT_TRUE(g->getStaticMethod());
  EXPECT_EQ(g->getTaskFunc(), getMethod("g")) << "8.24: the prototype's body is the out-of-block C::g";
  const hldb::FunctionDecl *const h = hldb::findByName<hldb::FunctionDecl>("h", c->getTaskFuncDecls());
  ASSERT_NE(h, nullptr);
  EXPECT_FALSE(h->getStaticMethod());
}

TEST_F(StaticMethodAccessTest, NonStaticProperty) {
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "x", 40, 7), nullptr);
}

TEST_F(StaticMethodAccessTest, InheritedNonStaticProperty) {
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "b", 41, 7), nullptr);
}

TEST_F(StaticMethodAccessTest, NonStaticMethodCall) {
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "nm", 42, 7), nullptr);
}

TEST_F(StaticMethodAccessTest, ThisHandle) {
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "this", 43, 7), nullptr);
}

TEST_F(StaticMethodAccessTest, NonStaticNamedEvent) {
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "e", 44, 9), nullptr);
}

TEST_F(StaticMethodAccessTest, OutOfBlockBodyOfStaticMethod) {
  EXPECT_NE(findEvent(EventType::IllegalNonstaticAccess, "x", 51, 5), nullptr);
}

TEST_F(StaticMethodAccessTest, StaticConstructor) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "new", 61, 10), nullptr);
}

TEST_F(StaticMethodAccessTest, VirtualConstructor) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "new", 64, 11), nullptr);
}

TEST_F(StaticMethodAccessTest, VirtualStaticMethod) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "vs", 68, 18), nullptr);
}

TEST_F(StaticMethodAccessTest, ThisInStaticPropertyInitializer) {
  EXPECT_NE(findEvent(EventType::IllegalThis, 69, 18), nullptr);
}

TEST_F(StaticMethodAccessTest, StaticInstanceConstant) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "k", 74, 20), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
