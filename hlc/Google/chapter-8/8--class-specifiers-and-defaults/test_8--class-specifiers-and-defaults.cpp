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

// Tests for:
//   - 8--override-specifiers.sv: the final specifier on classes and the initial, extends and final
//     specifiers on methods (8.3, 8.13, 8.20), legal uses and the errors the standard defines
//   - 8--constructor-default-arguments.sv: the default keyword in constructor argument lists, in
//     super.new and in the extends specifier (8.3, 8.17), legal uses and the errors the standard defines
//
// Checked: the legal declarations are in the model; each illegal one is reported at its line, naming
// the offending member or class.
//
// NOT CHECKED: that a method or class is final, initial or extends; the HLDB model has no field for
// these specifiers, so only the declarations and the errors are checked.
//
// The cases HLC does not handle yet are skipped with the reason, and assert what the standard requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/io_decl.h>
#include <hldb/task_func.h>
#include <hldb/unit.h>

#include <string_view>

namespace hlc {

class ClassSpecifiersAndDefaultsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8--class-specifiers-and-defaults.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  static const hldb::TaskFunc *getMethod(std::string_view cls, std::string_view name) {
    const hldb::ClassDefn *const c = getClass(cls);
    return (c == nullptr) ? nullptr : hldb::findByName<hldb::TaskFunc>(name, c->getMethods());
  }
};

TEST_F(ClassSpecifiersAndDefaultsTest, LegalOverrideSpecifiers) {
  GTEST_SKIP() << "HLC gives a syntax error on the final specifier of a class and on the initial, extends and "
                  "final specifiers of a method (IEEE 1800-2023 8.3, 8.20)";
  // 8.3: class_declaration ::= [ virtual ] class [ final_specifier ] class_identifier ...;
  // dynamic_override_specifiers ::= [ initial_or_extends_specifier ] [ final_specifier ]. 8.20 Example 3:
  // ":initial" on an override of a non-virtual method, ":extends" on an override of a virtual or pure
  // virtual method, and ":final" are OK.
  ASSERT_NE(getClass("ftop"), nullptr);
  for (std::string_view name : {"f1", "f2", "f4", "f3", "t1"}) {
    EXPECT_NE(getMethod("fa", name), nullptr) << name;
  }
  const hldb::TaskFunc *const f2 = getMethod("fa", "f2");
  ASSERT_NE(f2, nullptr);
  EXPECT_TRUE(f2->getVirtual());
  const hldb::TaskFunc *const f3 = getMethod("fa", "f3");
  ASSERT_NE(f3, nullptr);
  EXPECT_TRUE(f3->getVirtual()) << "8.20: the extends specifier does imply that the method is virtual";
}

TEST_F(ClassSpecifiersAndDefaultsTest, OverrideSpecifierRules) {
  GTEST_SKIP() << "HLC gives a syntax error on the final, initial and extends specifiers, so none of their "
                  "rules is checked (IEEE 1800-2023 8.3, 8.13, 8.20)";
  // 8.13: "An attempt to extend a class that was specified as final shall result in an error."
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "ftop", 39), nullptr);
  // 8.20: "An attempt by a subclass to override a method specified as final in a base class shall result
  // in an error, regardless of whether the method is declared virtual in either the subclass or the base."
  EXPECT_NE(findEvent(EventType::VirtualOverrideMismatch, "f4", 43), nullptr);
  // 8.20: "Specifying initial when overriding a virtual method within a subclass ... shall result in an
  // error."
  EXPECT_NE(findEvent(EventType::VirtualOverrideMismatch, "f2", 51), nullptr);
  // 8.20: "Specifying extends when not extending a virtual method from a base class shall result in an
  // error."
  EXPECT_NE(findEvent(EventType::VirtualOverrideMismatch, "f9", 55), nullptr);
  // 8.3 footnote 8: "It shall be illegal to use the final_specifier when declaring a pure virtual method".
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "p", 59), nullptr);
  // 8.20: "initial and extends are mutually exclusive; specifying both in a method declaration shall
  // result in an error." The syntax allows one initial_or_extends_specifier only.
  EXPECT_NE(findEvent(EventType::ParseError, 63, 28), nullptr);
  // 8.3 footnote 25: "The dynamic_override_specifiers shall only be legal on method declarations inside a
  // non-interface class scope."
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "q", 67), nullptr);
}

TEST_F(ClassSpecifiersAndDefaultsTest, LegalDefaultConstructorArguments) {
  GTEST_SKIP() << "HLC gives a syntax error on the default keyword in a constructor argument list, in "
                  "super.new and in the extends specifier (IEEE 1800-2023 8.17)";
  // 8.17: "The argument list of a subclass constructor may include all the arguments of the superclass
  // constructor by specifying the default keyword as an argument in the list." and "The default keyword
  // may also be specified as the sole argument in the extends specifier." (the classes of the 8.17
  // example)
  for (std::string_view name : {"A", "B", "C", "B2"}) {
    EXPECT_NE(getMethod(name, "new"), nullptr) << name;
  }
  ASSERT_NE(getClass("A2"), nullptr);
  const hldb::TaskFunc *const bnew = getMethod("B", "new");
  ASSERT_NE(bnew, nullptr);
  EXPECT_NE(hldb::findByName<hldb::IODecl>("size", bnew->getIODecls()), nullptr);
  const hldb::TaskFunc *const cnew = getMethod("C", "new");
  ASSERT_NE(cnew, nullptr);
  EXPECT_NE(hldb::findByName<hldb::IODecl>("enable", cnew->getIODecls()), nullptr);
}

TEST_F(ClassSpecifiersAndDefaultsTest, DefaultConstructorArgumentRules) {
  GTEST_SKIP() << "HLC gives a syntax error on the default keyword in a constructor argument list, so none of "
                  "its rules is checked (IEEE 1800-2023 8.3, 8.17)";
  // 8.3 footnote 9: "The default keyword shall appear at most once in a class constructor argument list."
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "default", 63), nullptr);
  // 8.17: "No argument in an argument list with the default keyword shall have the same name as an
  // argument in the superclass constructor."
  EXPECT_NE(findEvent(EventType::DuplicateDeclaration, "name", 67), nullptr);
  // 8.17: "It shall be an error to use the default keyword for super.new() if the default keyword was not
  // used in the constructor argument list."
  EXPECT_NE(findEvent(EventType::IllegalSuperNew, "D3", 71), nullptr);
  // 8.17: "If a user-defined new() method is provided for the subclass, then the constructor argument list
  // shall contain the default keyword." -- class D4 extends Base(default)
  EXPECT_NE(findEvent(EventType::IllegalSuperNew, "D4", 76), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
