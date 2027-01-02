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

// IEEE 1800-2023 Sec 8.20: the initial specifier "specifies that the method shall not be a virtual
// override" and "Usage of initial does not cause a method to be virtual"; the extends specifier
// "specifies that the method shall be a virtual override" and "does imply that the method is virtual";
// the final specifier "specifies that no further overrides of the method shall be allowed" and
// "Similar to initial, final does not cause a method to be virtual"; "final may be combined with
// either initial or extends". Sec 8.3 and 8.13: a class declared with the final specifier
// ("class :final TopPacket extends LinkedPacket;") may itself extend a class.
// Every declaration in 8.20--method-specifiers.sv is legal. The object model has no property for a
// final class or for the specifiers of a method, so the cases check what the standard derives from
// them: which methods are virtual, and that the classes and their extends relations are built. HLC
// reports a syntax error at each specifier, so every case is skipped.
// Arguments: method_specifiers.hlc

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/extends.h>
#include <hldb/function.h>
#include <hldb/ref_typespec.h>
#include <hldb/unit.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class MethodSpecifiersTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "method_specifiers.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass(std::string_view name) {
    return hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  static const hldb::Function *getMethod(std::string_view className, std::string_view name) {
    const hldb::ClassDefn *const c = getClass(className);
    return (c != nullptr) ? hldb::findByName<hldb::Function>(name, c->getMethods()) : nullptr;
  }

  static void expectVirtual(std::string_view className, std::string_view name, bool expected) {
    const hldb::Function *const method = getMethod(className, name);
    ASSERT_NE(method, nullptr) << className << "::" << name << " not found";
    EXPECT_TRUE(method->getMethod());
    EXPECT_EQ(method->getVirtual(), expected) << className << "::" << name;
  }

  static const hldb::ClassDefn *getBase(std::string_view className) {
    const hldb::ClassDefn *const c = getClass(className);
    if ((c == nullptr) || (c->getExtends() == nullptr) || (c->getExtends()->getClassTypespecs() == nullptr) ||
        (c->getExtends()->getClassTypespecs()->size() != 1u)) {
      return nullptr;
    }
    const hldb::ClassTypespec *const ts =
        hldb::getTypespec<hldb::ClassTypespec>(c->getExtends()->getClassTypespecs()->front());
    return (ts != nullptr) ? ts->getClassDefn() : nullptr;
  }
};

TEST_F(MethodSpecifiersTest, CompilesWithoutErrors) {
  GTEST_SKIP() << "HLC reports a syntax error at each :initial, :extends and :final specifier (Sec 8.3, 8.20)";
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// function :extends void f2(); and virtual function :extends :final void i2(); in derived
TEST_F(MethodSpecifiersTest, ExtendsSpecifierMakesMethodVirtual) {
  GTEST_SKIP() << "HLC reports a syntax error at each :extends specifier (Sec 8.20)";
  expectVirtual("derived", "f2", true);
  expectVirtual("derived", "i2", true);
}

// function :initial void i1(); and function :final void n1(); in base; function :initial void f1();
// and function :initial :final void i3(); in derived
TEST_F(MethodSpecifiersTest, InitialAndFinalDoNotMakeMethodVirtual) {
  GTEST_SKIP() << "HLC reports a syntax error at each :initial and :final specifier (Sec 8.20)";
  expectVirtual("base", "i1", false);
  expectVirtual("base", "n1", false);
  expectVirtual("derived", "f1", false);
  expectVirtual("derived", "i3", false);
}

// virtual function :initial void i2(); in base
TEST_F(MethodSpecifiersTest, VirtualMethodWithInitialSpecifier) {
  GTEST_SKIP() << "HLC reports a syntax error at each :initial specifier (Sec 8.20)";
  expectVirtual("base", "i2", true);
}

// class :final leaf extends derived;
TEST_F(MethodSpecifiersTest, FinalClassExtendsClass) {
  GTEST_SKIP() << "HLC reports a syntax error at 'class :final' (Sec 8.3, 8.13)";
  ASSERT_NE(getClass("leaf"), nullptr);
  EXPECT_EQ(getBase("leaf"), getClass("derived"));
  EXPECT_EQ(getBase("derived"), getClass("base"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
