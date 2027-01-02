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

// IEEE 1800-2023 Sec 8.4 and 8.6: a property or method is used through a handle of a class (or this),
// so it shall be declared in that class or one of its base classes. f, the inherited bf and bv, the
// extern method e, the property a, and the built-in randomize and srandom are legal.
// Sec 8.4: only equality, case equality, the conditional operator and assignment apply to class
// handles, and the class of one compared handle is assignment compatible with the other's (module
// ops: c1 == c2 is legal). Sec 8.16: a superclass handle is not assigned directly to a subclass
// variable (module handles: b = c and $cast(c, b) are legal). Sec 8.30.1: the parameter of
// weak_reference is a class type. Sec 8.26.9: rand_mode and constraint_mode are not legal with an
// interface class handle; randomize is.
// Arguments: undefined_class_member.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/unit.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class UndefinedClassMemberTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "undefined_class_member.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(UndefinedClassMemberTest, ReportsUndefinedMethodThroughThis) {
  EXPECT_NE(findEvent(EventType::NoMethodForType, "this", 28, 10), nullptr) << "C and B declare no method g";
}

TEST_F(UndefinedClassMemberTest, ReportsUndefinedMethodThroughHandle) {
  EXPECT_NE(findEvent(EventType::NoMethodForType, "c", 41, 7), nullptr) << "C and B declare no method g";
}

TEST_F(UndefinedClassMemberTest, ReportsUndefinedPropertyRead) {
  EXPECT_NE(findEvent(EventType::UndefinedMember, "nope", 45, 11), nullptr) << "C and B declare no property nope";
}

TEST_F(UndefinedClassMemberTest, ReportsUndefinedPropertyWrite) {
  EXPECT_NE(findEvent(EventType::UndefinedMember, "nope2", 46, 7), nullptr) << "C and B declare no property nope2";
}

// void'(this.randomize()); in C::h and c.srandom(1); in module top: Sec 18.6.1 and 18.13.3 declare
// randomize and srandom as built-in methods of every class.
TEST_F(UndefinedClassMemberTest, BuiltInMethodsBind) {
  const hldb::ClassDefn *const c = hldb::findByDefName<hldb::ClassDefn>("C", m_unit->getClassDefns());
  ASSERT_NE(c, nullptr);
  const hldb::Function *const h = hldb::findByName<hldb::Function>("h", c->getMethods());
  ASSERT_NE(h, nullptr);
  const hldb::Begin *const body = h->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 5u);
  const hldb::Operation *const cast = any_cast<hldb::Operation>(body->getStmts()->back());
  ASSERT_NE(cast, nullptr) << "void'(this.randomize()) is the last statement of C::h";
  ASSERT_NE(cast->getOperands(), nullptr);
  ASSERT_EQ(cast->getOperands()->size(), 2u);
  const hldb::FuncCall *const randomize = any_cast<hldb::FuncCall>(cast->getOperands()->back());
  ASSERT_NE(randomize, nullptr);
  ASSERT_NE(randomize->getTaskFunc(), nullptr) << "this.randomize() binds to the built-in method";
  EXPECT_EQ(randomize->getTaskFunc()->getName(), std::string_view("randomize"));

  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  const hldb::Initial *initial = nullptr;
  for (const hldb::Process *const process : *top->getProcesses()) {
    if ((initial = any_cast<hldb::Initial>(process)) != nullptr) break;
  }
  ASSERT_NE(initial, nullptr);
  const hldb::Begin *const block = initial->getStmt<hldb::Begin>();
  ASSERT_NE(block, nullptr);
  const hldb::FuncCall *const srandom = hldb::findByName<hldb::FuncCall>("srandom", block->getStmts());
  ASSERT_NE(srandom, nullptr);
  ASSERT_NE(srandom->getTaskFunc(), nullptr) << "c.srandom(1) binds to the built-in method";
  EXPECT_EQ(srandom->getTaskFunc()->getName(), std::string_view("srandom"));
}

TEST_F(UndefinedClassMemberTest, ReportsIncrementOfHandle) {
  EXPECT_NE(findEvent(EventType::IllegalOperandType, "c1", 57, 5), nullptr);
}

TEST_F(UndefinedClassMemberTest, ReportsArithmeticOnHandle) {
  EXPECT_NE(findEvent(EventType::IllegalOperandType, "c1", 58, 9), nullptr);
}

TEST_F(UndefinedClassMemberTest, ReportsRelationalOnHandles) {
  EXPECT_NE(findEvent(EventType::IllegalOperandType, "c1", 59, 9), nullptr);
}

TEST_F(UndefinedClassMemberTest, ReportsEqualityOfUnrelatedHandles) {
  EXPECT_NE(findEvent(EventType::IllegalOperandType, "e1", 60, 15), nullptr);
}

TEST_F(UndefinedClassMemberTest, ReportsSuperclassHandleAssignedToSubclass) {
  EXPECT_NE(findEvent(EventType::IncompatibleTypes, 78, 9), nullptr);
}

TEST_F(UndefinedClassMemberTest, ReportsWeakReferenceOfNonClassType) {
  EXPECT_NE(findEvent(EventType::TypeParamKindMismatch, "T", 74, 20), nullptr);
}

TEST_F(UndefinedClassMemberTest, ReportsRandModeOnInterfaceClassHandle) {
  EXPECT_NE(findEvent(EventType::NoMethodForType, "ir", 81, 5), nullptr);
}

TEST_F(UndefinedClassMemberTest, ReportsConstraintModeOnInterfaceClassHandle) {
  EXPECT_NE(findEvent(EventType::NoMethodForType, "ir", 82, 5), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
