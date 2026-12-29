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

// Tests for 8--class-rules-illegal.sv: declarations, assignments and calls that break a "shall",
// "illegal", "cannot" or "not allowed" rule of Clause 8. Every rule here is decidable from the source
// (declared qualifiers, class relations, prototypes); none needs elaboration.
//
// Checked: an error is reported at the offending declaration or statement (line in the fixture),
// naming the offending member where the rule is about one.
//
// The cases HLC does not report yet are skipped with the reason, and assert the error the standard
// requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

namespace hlc {

class ClassRulesIllegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8--class-rules-illegal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(ClassRulesIllegalTest, ComparisonOfHandlesOfUnrelatedClasses) {
  GTEST_SKIP() << "HLC accepts == between handles of two unrelated classes (IEEE 1800-2023 8.4)";
  // 8.4: "Equality (==), inequality (!=) with another class object or with null. One of the objects
  // being compared shall be assignment compatible with the other." -- ha_cls a == hb_cls b
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 113), nullptr);
}

TEST_F(ClassRulesIllegalTest, ArithmeticOnAHandle) {
  GTEST_SKIP() << "HLC accepts a++ on a class handle (IEEE 1800-2023 8.4)";
  // 8.4: "Only the following operators are valid on object handles: ..." (equality, case equality,
  // conditional operator, assignment); Table 8-1: arithmetic operations (such as incrementing) are not
  // allowed on an object handle.
  EXPECT_NE(findEvent(EventType::IllegalOperandType, "a", 114), nullptr);
}

TEST_F(ClassRulesIllegalTest, DataTypeAccessedThroughAHandle) {
  GTEST_SKIP() << "HLC does not report the type T accessed through the class handle v in (v.T)'(3.45); it "
                  "reports the operand 3.45 instead (IEEE 1800-2023 8.5)";
  // 8.5: "Accessing data types using a class handle is not allowed." -- (v.T)'(3.45) // ILLEGAL
  EXPECT_NE(findEvent(EventType::IllegalHierTypeReference, "T", 115), nullptr);
}

TEST_F(ClassRulesIllegalTest, StaticOrVirtualConstructor) {
  GTEST_SKIP() << "HLC accepts a constructor declared static or virtual (IEEE 1800-2023 8.7)";
  // 8.7: "A constructor shall not be declared as a static (see 8.10) or virtual method (see 8.20)."
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "new", 28), nullptr) << "static function new()";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "new", 31), nullptr) << "virtual function new()";
}

TEST_F(ClassRulesIllegalTest, VirtualStaticMethod) {
  GTEST_SKIP() << "HLC accepts a method declared both virtual and static (IEEE 1800-2023 8.10)";
  // 8.10: "Static methods cannot be virtual."
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "v", 34), nullptr);
}

TEST_F(ClassRulesIllegalTest, DuplicateOrConflictingQualifiers) {
  GTEST_SKIP() << "HLC accepts local protected, a repeated qualifier, rand randc and virtual virtual on a "
                  "class member (IEEE 1800-2023 8.3, 8.18)";
  // 8.18: "It shall be an error to define members to be both local and protected or to duplicate any of
  // the other modifiers." 8.3, Syntax 8-1 footnote 10: "In any one declaration, only one of protected or
  // local is allowed, only one of rand or randc is allowed, and static and/or virtual can appear only
  // once."
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "a", 41), nullptr) << "local protected";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "b", 42), nullptr) << "local local";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "c", 43), nullptr) << "rand randc";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "w", 44), nullptr) << "virtual virtual";
}

TEST_F(ClassRulesIllegalTest, StaticInstanceConstant) {
  GTEST_SKIP() << "HLC accepts an instance constant (a const property without an initial value) declared "
                  "static (IEEE 1800-2023 8.19)";
  // 8.19: "an instance constant cannot be declared static because doing so would disallow all
  // assignments in the constructor."
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "k", 48), nullptr);
}

TEST_F(ClassRulesIllegalTest, ConstantAssignedOutsideItsPlace) {
  // 8.19: global constants "cannot be assigned a value anywhere other than in the declaration"; for an
  // instance constant "the assignment can only be done once in the corresponding class constructor".
  EXPECT_NE(findEvent(EventType::AssignmentToConst, "g", 54, 19), nullptr) << "global constant in new()";
  EXPECT_NE(findEvent(EventType::AssignmentToConst, "i", 55, 22), nullptr) << "instance constant in m()";
}

TEST_F(ClassRulesIllegalTest, VirtualOverrideReturnTypeAndDefaults) {
  GTEST_SKIP() << "HLC accepts a virtual override whose return type does not match and one whose argument "
                  "default is added or removed (IEEE 1800-2023 8.20)";
  // 8.20: "The return type of a virtual function shall be either: a matching type (see 6.22.1) or a
  // derived class type of the return type of the virtual function in the superclass. It is not
  // necessary to have matching default expressions, but the presence of a default shall match."
  EXPECT_NE(findEvent(EventType::VirtualOverrideMismatch, "r", 64), nullptr) << "string r() overrides bit r()";
  EXPECT_NE(findEvent(EventType::VirtualOverrideMismatch, "d", 65), nullptr) << "default removed";
  EXPECT_NE(findEvent(EventType::VirtualOverrideMismatch, "n", 66), nullptr) << "default added";
}

TEST_F(ClassRulesIllegalTest, PureVirtualMethodNotImplemented) {
  GTEST_SKIP() << "HLC accepts a non-abstract class that extends an abstract class without implementing its "
                  "pure virtual method (IEEE 1800-2023 8.21)";
  // 8.21: "all pure virtual methods shall have overridden implementations in order to be extended by a
  // non-abstract class." -- class ac_cls extends ab_cls leaves p unimplemented.
  EXPECT_NE(findEvent(EventType::MissingImplementation, "p", 72), nullptr);
}

TEST_F(ClassRulesIllegalTest, OutOfBlockDefaultOrIdentifierDiffersFromThePrototype) {
  GTEST_SKIP() << "HLC accepts an out-of-block body whose default value differs from the prototype's, and one "
                  "whose argument type name resolves to another declaration (IEEE 1800-2023 8.24)";
  // 8.24: "If a default argument value is specified in the out-of-block declaration, then there shall be a
  // syntactically identical default argument value specified in the prototype." and "It shall be an
  // error if an identifier referenced in the prototype does not resolve to the same declaration as the
  // declaration resolved for the corresponding identifier in the out-of-block method declaration's
  // header."
  EXPECT_NE(findEvent(EventType::ExternPrototypeMismatch, "f", 79), nullptr) << "default 2 against 1";
  EXPECT_NE(findEvent(EventType::ExternPrototypeMismatch, "f", 88), nullptr) << "RT: typedef int vs rs_cls::RT";
}

TEST_F(ClassRulesIllegalTest, SecondOutOfBlockBody) {
  // 8.24: "It shall be an error if more than one out-of-block declaration is provided for a particular
  // extern method."
  EXPECT_NE(findEvent(EventType::MultiplyDefinedTaskFunc, "g", 81, 1), nullptr);
}

TEST_F(ClassRulesIllegalTest, InterfaceClassMethodNotImplemented) {
  GTEST_SKIP() << "HLC accepts a class, or a virtual class, that implements an interface class without "
                  "implementing or redeclaring its pure virtual method (IEEE 1800-2023 8.26, 8.26.7)";
  // 8.26: "Each pure virtual method from an interface class shall have a virtual method implementation in
  // order to be implemented by a non-abstract class." 8.26.7: "It shall be illegal to use an interface
  // class to partially define a virtual class without fulfilling the interface class prototype
  // requirements."
  EXPECT_NE(findEvent(EventType::MissingImplementation, "g", 93), nullptr) << "class in_cls";
  EXPECT_NE(findEvent(EventType::MissingImplementation, "g", 95), nullptr) << "virtual class iv_cls";
}

TEST_F(ClassRulesIllegalTest, ThisOutsideAClass) {
  // 8.11: "The this keyword shall only be used as type(this) (see 6.23) or within non-static class
  // methods, constraints, inlined constraint methods, or covergroups embedded within classes (see 19.4);
  // otherwise, an error shall be issued." -- this in a compilation-unit function.
  EXPECT_NE(findEvent(EventType::IllegalThis, 101, 10), nullptr);
}

TEST_F(ClassRulesIllegalTest, SuperclassHandleAssignedToASubclassVariable) {
  GTEST_SKIP() << "HLC accepts a superclass handle assigned to a subclass variable (IEEE 1800-2023 8.16)";
  // 8.16: "It shall be illegal to directly assign a variable of a superclass type to a variable of one of
  // its subclass types." -- sh = bh
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 116), nullptr);
}

TEST_F(ClassRulesIllegalTest, RandModeAndConstraintModeOnAnInterfaceClassHandle) {
  GTEST_SKIP() << "HLC accepts rand_mode() and constraint_mode() called through an interface class handle "
                  "(IEEE 1800-2023 8.26.9)";
  // 8.26.9: "Use of rand_mode and constraint_mode shall not be legal as a consequence of the name
  // resolution rules and the fact that interface classes are not permitted to contain data members."
  EXPECT_NE(findEvent(EventType::NoMethodForType, "rand_mode", 117), nullptr);
  EXPECT_NE(findEvent(EventType::NoMethodForType, "constraint_mode", 118), nullptr);
}

TEST_F(ClassRulesIllegalTest, WeakReferenceToANonClassType) {
  GTEST_SKIP() << "HLC accepts weak_reference #(int) (IEEE 1800-2023 8.30.1)";
  // 8.30.1: "The parameter type T shall be a class type; all other types shall result in a compiler
  // error."
  EXPECT_NE(findEvent(EventType::TypeParamKindMismatch, "T", 111), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
