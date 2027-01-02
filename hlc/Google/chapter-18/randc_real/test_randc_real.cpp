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

// IEEE 1800-2023 Sec 18.4: a real property cannot be randc.
// The other rules of Sec 18.4: C_types declares variables of types that cannot be randc, or neither rand nor
// randc; the typedefs ps_rand_t to pu_randc_t have a random member in a packed structure or union; C_qualifiers
// breaks footnote 10 of Syntax 18-1. Classes L and packet hold the legal random variables.
// Randomizing and resizing an array happen at run time and are not checked; the constraint on the size is.
// Arguments: randc_real.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constraint.h>
#include <hldb/func_call.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/typespec_member.h>
#include <hldb/union.h>
#include <hldb/union_typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class RandcRealTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "randc_real.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *findClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  static const hldb::Variable *findProperty(std::string_view className, std::string_view name) {
    const hldb::ClassDefn *const defn = findClass(className);
    return (defn == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, defn->getVariables());
  }

  // The property 'name' of class L has the given vpiRandType.
  static void expectRandType(std::string_view name, int32_t randType) {
    const hldb::Variable *const variable = findProperty("L", name);
    ASSERT_NE(variable, nullptr) << name;
    EXPECT_EQ(variable->getRandType(), randType) << name;
    EXPECT_EQ(variable->getIsRandomized(), randType != vpiNotRand) << name;
  }

  static void expectArray(std::string_view name, int32_t randType, int32_t arrayType, hldb::AnyType elemType) {
    expectRandType(name, randType);
    const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(findProperty("L", name));
    ASSERT_NE(array, nullptr) << name;
    EXPECT_FALSE(array->getPacked()) << name;
    EXPECT_EQ(array->getArrayType(), arrayType) << name;
    const hldb::Typespec *const elem = hldb::getElemTypespec(array);
    ASSERT_NE(elem, nullptr) << name;
    EXPECT_EQ(elem->getAnyType(), elemType) << name;
  }

  // The member 'name' of the unpacked structure packet::header, the type of packet::h1.
  static const hldb::TypespecMember *findHeaderMember(std::string_view name) {
    const hldb::StructTypespec *const typespec =
        hldb::getTypedefTarget<hldb::StructTypespec>(findProperty("packet", "h1"));
    if ((typespec == nullptr) || (typespec->getStruct() == nullptr)) return nullptr;
    return hldb::findByName<hldb::TypespecMember>(name, typespec->getStruct()->getMembers());
  }
};

TEST_F(RandcRealTest, ReportsRandcReal) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "r", 20, 14), nullptr) << "randc real r";
}

// IEEE 1800-2023 Sec 18.4: "Object handles shall not be declared randc."
TEST_F(RandcRealTest, ReportsRandcHandle) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "c_handle", 38, 13), nullptr);
}

// IEEE 1800-2023 Sec 18.4: "Unpacked structures shall not be declared randc."
TEST_F(RandcRealTest, ReportsRandcUnpackedStruct) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "c_struct", 39, 14), nullptr);
}

// IEEE 1800-2023 Sec 18.4: "Unpacked unions shall not be declared rand or randc."
TEST_F(RandcRealTest, ReportsRandomUnpackedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "r_union", 40, 13), nullptr) << "rand";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "c_union", 41, 14), nullptr) << "randc";
}

// IEEE 1800-2023 Sec 18.4: "Packed tagged unions shall not be declared rand or randc."
TEST_F(RandcRealTest, ReportsRandomPackedTaggedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "r_tagged", 42, 13), nullptr) << "rand";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "c_tagged", 43, 14), nullptr) << "randc";
}

// IEEE 1800-2023 Sec 18.4: "Members of packed structures shall not have a rand or randc modifier."
TEST_F(RandcRealTest, ReportsRandomPackedStructMember) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionQualifier, "s_rand", 47, 40), nullptr) << "rand";
  EXPECT_NE(findEvent(EventType::IllegalStructUnionQualifier, "s_randc", 48, 41), nullptr) << "randc";
}

// IEEE 1800-2023 Sec 18.4: "Members of packed untagged unions shall not have a rand or randc modifier."
TEST_F(RandcRealTest, ReportsRandomPackedUnionMember) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionQualifier, "u_rand", 49, 39), nullptr) << "rand";
  EXPECT_NE(findEvent(EventType::IllegalStructUnionQualifier, "u_randc", 50, 40), nullptr) << "randc";
}

// IEEE 1800-2023 Syntax 18-1, footnote 10: "In any one declaration, only one of protected or local is allowed,
// only one of rand or randc is allowed, and static and/or virtual can appear only once."
TEST_F(RandcRealTest, ReportsRandWithRandc) {
  GTEST_SKIP() << "HLC accepts 'rand randc bit [3:0] x;'; it should report that only one of rand or randc is allowed "
                  "per IEEE 1800-2023 Sec 18.4, footnote 10. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "q_rand_randc"), nullptr) << "rand randc";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "q_randc_rand"), nullptr) << "randc rand";
}

TEST_F(RandcRealTest, ReportsLocalWithProtected) {
  GTEST_SKIP() << "HLC accepts 'local protected int x;'; it should report that only one of protected or local is "
                  "allowed per IEEE 1800-2023 Sec 18.4, footnote 10. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "q_local_protected"), nullptr);
}

TEST_F(RandcRealTest, ReportsRepeatedStatic) {
  GTEST_SKIP() << "HLC accepts 'static static int x;'; it should report that static can appear only once per IEEE "
                  "1800-2023 Sec 18.4, footnote 10. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "q_static_static"), nullptr);
}

// The footnote also applies to the method_qualifier of a class method (A.1.9).
TEST_F(RandcRealTest, ReportsRepeatedVirtual) {
  GTEST_SKIP() << "HLC accepts 'virtual virtual function void f();' in a class; it should report that virtual can "
                  "appear only once per IEEE 1800-2023 A.1.9, footnote 10. Fix pending.";
  EXPECT_NE(findEvent(EventType::IllegalQualifier, "q_virtual_virtual"), nullptr);
}

// IEEE 1800-2023 Sec 18.4: "The solver can randomize singular variables of any integral or real type."
TEST_F(RandcRealTest, SingularVariables) {
  expectRandType("len", vpiRand);
  expectRandType("r_real", vpiRand);
  expectRandType("not_random", vpiNotRand);
  const hldb::Typespec *const real = hldb::getTypespec(findProperty("L", "r_real"));
  ASSERT_NE(real, nullptr);
  EXPECT_EQ(real->getAnyType(), hldb::AnyType::RealTypespec);
}

// IEEE 1800-2023 Sec 18.4: "Dynamic arrays, associative arrays and queues can be declared rand or randc."
TEST_F(RandcRealTest, DynamicAssociativeAndQueueArrays) {
  expectArray("data", vpiRand, vpiDynamicArray, hldb::AnyType::IntegerTypespec);
  expectArray("c_dynamic", vpiRandC, vpiDynamicArray, hldb::AnyType::BitTypespec);
  expectArray("r_assoc", vpiRand, vpiAssocArray, hldb::AnyType::IntTypespec);
  expectArray("c_assoc", vpiRandC, vpiAssocArray, hldb::AnyType::BitTypespec);
  expectArray("r_queue", vpiRand, vpiQueueArray, hldb::AnyType::IntTypespec);
  expectArray("c_queue", vpiRandC, vpiQueueArray, hldb::AnyType::BitTypespec);
}

// IEEE 1800-2023 Sec 18.4: "The array size constraint is declared using the size method", data.size == len.
TEST_F(RandcRealTest, ArraySizeConstraint) {
  const hldb::ClassDefn *const defn = findClass("L");
  ASSERT_NE(defn, nullptr);
  const hldb::Constraint *const constraint = hldb::findByName<hldb::Constraint>("db", defn->getConstraints());
  ASSERT_NE(constraint, nullptr);
  ASSERT_NE(constraint->getConstraintItems(), nullptr);
  ASSERT_EQ(constraint->getConstraintItems()->size(), 1u);
  const hldb::Operation *const equal = any_cast<hldb::Operation>(constraint->getConstraintItems()->front());
  ASSERT_NE(equal, nullptr);
  EXPECT_EQ(equal->getOpType(), vpiEqOp);
  ASSERT_NE(equal->getOperands(), nullptr);
  ASSERT_EQ(equal->getOperands()->size(), 2u);

  const hldb::FuncCall *const size = any_cast<hldb::FuncCall>(equal->getOperands()->front());
  ASSERT_NE(size, nullptr) << "data.size is a method call";
  EXPECT_EQ(size->getName(), std::string_view("size"));
  const hldb::Variable *const data = findProperty("L", "data");
  ASSERT_NE(data, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(size->getPrefix()), data);
  const hldb::Variable *const len = findProperty("L", "len");
  ASSERT_NE(len, nullptr);
  EXPECT_EQ(hldb::getActual<hldb::Variable>(equal->getOperands()->back()), len);
}

// IEEE 1800-2023 Sec 18.4: "An object handle can be declared rand".
TEST_F(RandcRealTest, RandHandle) {
  expectRandType("r_handle", vpiRand);
  const hldb::ClassTypespec *const typespec = hldb::getTypespec<hldb::ClassTypespec>(findProperty("L", "r_handle"));
  ASSERT_NE(typespec, nullptr);
  const hldb::ClassDefn *const obj = findClass("obj");
  ASSERT_NE(obj, nullptr);
  EXPECT_EQ(typespec->getClassDefn(), obj);
  EXPECT_NE(hldb::findByName<hldb::Variable>("v", obj->getVariables()), nullptr);
}

// IEEE 1800-2023 Sec 18.4: a packed structure and a packed untagged union "can be declared rand or randc".
TEST_F(RandcRealTest, PackedStructsAndUnions) {
  expectRandType("r_struct", vpiRand);
  expectRandType("c_struct", vpiRandC);
  expectRandType("r_union", vpiRand);
  expectRandType("c_union", vpiRandC);
  for (const std::string_view name : {"r_struct", "c_struct"}) {
    const hldb::StructTypespec *const typespec = hldb::getTypedefTarget<hldb::StructTypespec>(findProperty("L", name));
    ASSERT_NE(typespec, nullptr) << name;
    ASSERT_NE(typespec->getStruct(), nullptr) << name;
    EXPECT_TRUE(typespec->getStruct()->getPacked()) << name;
  }
  for (const std::string_view name : {"r_union", "c_union"}) {
    const hldb::UnionTypespec *const typespec = hldb::getTypedefTarget<hldb::UnionTypespec>(findProperty("L", name));
    ASSERT_NE(typespec, nullptr) << name;
    ASSERT_NE(typespec->getUnion(), nullptr) << name;
    EXPECT_TRUE(typespec->getUnion()->getPacked()) << name;
    EXPECT_FALSE(typespec->getUnion()->getTagged()) << name;
  }
}

// IEEE 1800-2023 Sec 18.4: "An unpacked structure can be declared rand".
TEST_F(RandcRealTest, RandUnpackedStruct) {
  const hldb::Variable *const h1 = findProperty("packet", "h1");
  ASSERT_NE(h1, nullptr);
  EXPECT_EQ(h1->getRandType(), vpiRand);
  const hldb::StructTypespec *const typespec = hldb::getTypedefTarget<hldb::StructTypespec>(h1);
  ASSERT_NE(typespec, nullptr);
  ASSERT_NE(typespec->getStruct(), nullptr);
  EXPECT_FALSE(typespec->getStruct()->getPacked());
  for (const std::string_view name : {"addr", "crc", "data"}) {
    EXPECT_NE(findHeaderMember(name), nullptr) << name;
  }
}

// IEEE 1800-2023 Sec 18.4: a member of an unpacked structure "can be made random by having a rand or randc
// modifier in the declaration of its type"; its vpiRandType (Sec 37.25) is vpiRand, vpiRandC or vpiNotRand (Sec 37.17).
TEST_F(RandcRealTest, RandTypeOfUnpackedStructMembers) {
  GTEST_SKIP() << "HLC only records whether a structure member is random: 'randc int addr;' and 'rand byte data[];' "
                  "look the same; vpiRandType should tell them apart per IEEE 1800-2023 Sec 37.25. Fix pending.";
  const hldb::TypespecMember *const addr = findHeaderMember("addr");
  ASSERT_NE(addr, nullptr);
  EXPECT_EQ(static_cast<int32_t>(addr->getRandType()), vpiRandC);
  const hldb::TypespecMember *const data = findHeaderMember("data");
  ASSERT_NE(data, nullptr);
  EXPECT_EQ(static_cast<int32_t>(data->getRandType()), vpiRand);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
