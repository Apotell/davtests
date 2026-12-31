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

// IEEE 1800-2023 Sec 7.2: a void member is legal only in a tagged union. Sec 7.2.1, 7.3.1, 7.3.2:
// the members of a packed structure or union shall be of packed types. Sec 7.3: dynamic and chandle
// types can only be used in tagged unions. The ok*_t types, including packed arrays of a packed typedef, are legal.
// Sec 7.2.2: a member of an unpacked structure containing a union cannot have a default value, and a
// default value is a constant expression. Sec 7.3.1: the members of a hard packed union have the same
// size; a soft packed union (ok6_t) may mix sizes. Sec 7.2, footnote 17: a packed dimension on a struct
// needs the packed keyword, on a union the soft and/or packed keyword. Sec 7.2.1: an unpacked structure
// cannot be signed (s8_t; the grammar allows signing only after packed).
// Arguments: illegal_struct_union_member.hlc

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>
#include <hldb/union.h>
#include <hldb/union_typespec.h>

#include <gtest/gtest.h>

namespace hlc {

class IllegalStructUnionMemberTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "illegal_struct_union_member.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(IllegalStructUnionMemberTest, ReportsVoidInStruct) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "v", 23, 25), nullptr) << "void member of a struct";
}

TEST_F(IllegalStructUnionMemberTest, ReportsVoidInUntaggedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "v", 24, 24), nullptr)
      << "void member of an untagged union";
}

TEST_F(IllegalStructUnionMemberTest, ReportsRealInPackedStruct) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "r", 26, 32), nullptr)
      << "real member of a packed struct";
}

TEST_F(IllegalStructUnionMemberTest, ReportsUnpackedStructInPackedStruct) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "u", 27, 32), nullptr)
      << "unpacked struct member of a packed struct";
}

TEST_F(IllegalStructUnionMemberTest, ReportsRealThroughTypedef) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "r", 28, 34), nullptr)
      << "real_t is a real";
}

TEST_F(IllegalStructUnionMemberTest, ReportsShortrealInPackedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "r", 29, 36), nullptr)
      << "shortreal member of a packed union";
}

TEST_F(IllegalStructUnionMemberTest, ReportsRealInPackedTaggedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "r", 30, 38), nullptr)
      << "real member of a packed tagged union";
}

TEST_F(IllegalStructUnionMemberTest, ReportsQueueInUntaggedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "q", 31, 23), nullptr)
      << "queue member of an untagged union";
}

TEST_F(IllegalStructUnionMemberTest, ReportsChandleInUntaggedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "h", 32, 27), nullptr)
      << "chandle member of an untagged union";
}

TEST_F(IllegalStructUnionMemberTest, ReportsStringInUntaggedUnion) {
  EXPECT_NE(findEvent(EventType::IllegalStructUnionMember, "s", 33, 26), nullptr)
      << "string member of an untagged union";
}

TEST_F(IllegalStructUnionMemberTest, ReportsDefaultInStructContainingUnion) {
  EXPECT_NE(findEvent(EventType::IllegalDefaultValue, 38, 55), nullptr)
      << "s5_t contains a union, so its member c cannot have a default value";
}

TEST_F(IllegalStructUnionMemberTest, ReportsHardPackedUnionMembersOfDifferentSizes) {
  EXPECT_NE(findEvent(EventType::PackedUnionSizeMismatch, "u7_t", 39, 11), nullptr)
      << "the members of a hard packed union shall all be the same size";
}

TEST_F(IllegalStructUnionMemberTest, ReportsStructPackedDimensionWithoutPacked) {
  EXPECT_NE(findEvent(EventType::IllegalPackedArrayType, "s6", 40, 3), nullptr)
      << "a packed dimension on a struct needs the packed keyword";
}

TEST_F(IllegalStructUnionMemberTest, ReportsUnionPackedDimensionWithoutPacked) {
  EXPECT_NE(findEvent(EventType::IllegalPackedArrayType, "u8", 41, 3), nullptr)
      << "a packed dimension on a union needs the soft and/or packed keyword";
}

TEST_F(IllegalStructUnionMemberTest, ReportsDefaultThatIsNotConstant) {
  EXPECT_NE(findEvent(EventType::NotAConstantExpression, "nc", 43, 28), nullptr)
      << "the default value of a member shall be a constant expression";
}

TEST_F(IllegalStructUnionMemberTest, SoftPackedUnionMayMixMemberSizes) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const ts = hldb::findByName<hldb::TypedefTypespec>("ok6_t", top->getTypespecs());
  ASSERT_NE(ts, nullptr);
  ASSERT_NE(ts->getTypedef(), nullptr);
  ASSERT_NE(ts->getTypedef()->getAlias(), nullptr);
  const hldb::UnionTypespec *const ut = ts->getTypedef()->getAlias()->getActual<hldb::UnionTypespec>();
  ASSERT_NE(ut, nullptr);
  ASSERT_NE(ut->getUnion(), nullptr);
  EXPECT_TRUE(ut->getUnion()->getPacked());
  EXPECT_TRUE(ut->getUnion()->getSoft());
  EXPECT_FALSE(ut->getUnion()->getTagged());
  ASSERT_NE(ut->getUnion()->getMembers(), nullptr);
  EXPECT_EQ(ut->getUnion()->getMembers()->size(), 2u);
}

TEST_F(IllegalStructUnionMemberTest, RejectsSignedUnpackedStruct) {
  EXPECT_NE(findEvent(EventType::ParseError, 45, 17), nullptr)
      << "signing is allowed only after the packed keyword";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
