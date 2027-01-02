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

// IEEE 1800-2023 Sec 8.26 and A.1.2: a class extends a class and implements interface classes; an
// interface class extends interface classes only. Sec 8.26.4: "A class shall not implement a type
// parameter, nor shall an interface class extend a type parameter." IB, Good and R are legal.
// Sec 8.26.4 also: "An interface class shall be declared before it is implemented or extended": ImplFwd and
// IFwdB name IFwd when only its forward typedef precedes them. ImplLater is legal: ILater is defined first.
// Sec 8.21 and 8.26: a non-abstract class implements the pure virtual methods it extends (NoImpl) and
// the methods of the interface classes it implements (MissG); Sec 8.26.7: a virtual class implements
// them or redeclares them pure virtual (PartG). StillAbs, WithImpl and RedeclG are legal. Sec 8.26.8:
// a default in an interface class method is a constant expression (ID::f) and an implementing method
// has the same default (DefImpl::h); DefOk is legal.
// Arguments: illegal_inheritance.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/implements.h>
#include <hldb/ref_typespec.h>
#include <hldb/unit.h>

#include <string_view>

#include <gtest/gtest.h>

namespace hlc {

class IllegalInheritanceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_inheritance.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalInheritanceTest, ReportsClassExtendingInterfaceClass) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "IA", 29, 26), nullptr)
      << "a class extends the interface class IA";
}

TEST_F(IllegalInheritanceTest, ReportsInterfaceClassExtendingClass) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "Base", 31, 32), nullptr)
      << "an interface class extends the class Base";
}

TEST_F(IllegalInheritanceTest, ReportsClassImplementingClass) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "Base", 33, 26), nullptr)
      << "a class implements the class Base";
}

TEST_F(IllegalInheritanceTest, ReportsClassImplementingTypeParameter) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "T", 35, 35), nullptr)
      << "a class implements its type parameter T (Sec 8.26.4)";
}

TEST_F(IllegalInheritanceTest, ReportsInterfaceClassExtendingTypeParameter) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "T", 37, 42), nullptr)
      << "an interface class extends its type parameter T (Sec 8.26.4)";
}

TEST_F(IllegalInheritanceTest, ReportsClassImplementingForwardTypedef) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "IFwd", 45, 26), nullptr)
      << "a class implements IFwd before its definition, after only its forward typedef (Sec 8.26.4)";
}

TEST_F(IllegalInheritanceTest, ReportsInterfaceClassExtendingForwardTypedef) {
  EXPECT_NE(findEvent(EventType::IllegalInheritance, "IFwd", 47, 31), nullptr)
      << "an interface class extends IFwd before its definition, after only its forward typedef (Sec 8.26.4)";
}

TEST_F(IllegalInheritanceTest, ImplementsInterfaceClassDefinedBefore) {
  // ILater is defined before ImplLater implements it; the forward typedef between them changes nothing
  // (Sec 6.18), so the implements list names the interface class itself.
  const hldb::ClassDefn *const impl = hldb::findByDefName<hldb::ClassDefn>("ImplLater", m_unit->getClassDefns());
  ASSERT_NE(impl, nullptr);
  const hldb::Implements *const implements = impl->getImplements();
  ASSERT_NE(implements, nullptr);
  ASSERT_NE(implements->getClassTypespecs(), nullptr);
  ASSERT_EQ(implements->getClassTypespecs()->size(), 1u);
  const hldb::ClassTypespec *const ts = hldb::getTypespec<hldb::ClassTypespec>(implements->getClassTypespecs()->front());
  ASSERT_NE(ts, nullptr) << "ILater resolves to a class type";
  ASSERT_NE(ts->getClassDefn(), nullptr);
  EXPECT_EQ(ts->getClassDefn()->getDefName(), std::string_view("ILater"));
  EXPECT_TRUE(ts->getClassDefn()->getIsInterfaceClass());
}

TEST_F(IllegalInheritanceTest, ReportsUnimplementedPureVirtualMethod) {
  EXPECT_NE(findEvent(EventType::MissingImplementation, "p", 61, 1), nullptr);
}

TEST_F(IllegalInheritanceTest, ReportsUnimplementedInterfaceMethod) {
  EXPECT_NE(findEvent(EventType::MissingImplementation, "g", 73, 1), nullptr);
}

TEST_F(IllegalInheritanceTest, ReportsVirtualClassNeitherImplementingNorRedeclaring) {
  EXPECT_NE(findEvent(EventType::MissingImplementation, "g", 75, 1), nullptr);
}

TEST_F(IllegalInheritanceTest, ReportsInterfaceMethodDefaultNotConstant) {
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, 83, 40), nullptr);
}

TEST_F(IllegalInheritanceTest, ReportsImplementationWithDifferentDefault) {
  EXPECT_NE(findEvent(EventType::VirtualOverrideMismatch, "h", 88, 11), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
