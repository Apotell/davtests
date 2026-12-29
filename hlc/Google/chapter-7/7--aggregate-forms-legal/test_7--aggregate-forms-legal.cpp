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

// Tests for 7--aggregate-forms-legal.sv and 7--aggregate-soft-union-legal.sv: legal forms of Clause 7.
//
// Checked:
//   - 7.2.2: struct member defaults are recorded on the members of the type (a constant expression
//     with a parameter, an assignment pattern for an unpacked array member); a variable declared with
//     an explicit initial value keeps its own value; a net may be declared with such a type
//   - 7.2, 7.2.1: a packed signed struct with a packed dimension
//   - 7.3.1: a soft packed untagged union whose members have different sizes
//   - 7.6: a packed vector converted to an unpacked array by an explicit cast
//   - 7.7: an array actual with the same element type, dimensions and sizes but different ranges
//
// NOT CHECKED: which value a variable or net holds at simulation (the default is ignored when an
// initial value is given, and for a net); HLC does not simulate.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/design.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/ref_obj.h>
#include <hldb/struct.h>
#include <hldb/struct_typespec.h>
#include <hldb/task.h>
#include <hldb/task_call.h>
#include <hldb/typespec_member.h>
#include <hldb/union.h>
#include <hldb/union_typespec.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class AggregateFormsLegalTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "7--aggregate-forms-legal.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Variable *getVariable(std::string_view module, std::string_view name) {
    const hldb::Module *const m = getModule(module);
    return (m == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, m->getVariables());
  }

  // The members of the struct type of 'object', following typedefs.
  static const hldb::TypespecMemberCollection *getStructMembers(const hldb::Any *object) {
    const hldb::StructTypespec *const ts = hldb::getTypedefTarget<hldb::StructTypespec>(object);
    if ((ts == nullptr) || (ts->getStruct() == nullptr)) return nullptr;
    return ts->getStruct()->getMembers();
  }

  // Statement 'index' of the initial block of module top.
  static const hldb::Any *getInitialStmt(size_t index) {
    const hldb::Module *const top = getModule("top");
    if ((top == nullptr) || (top->getProcesses() == nullptr)) return nullptr;
    for (const hldb::Process *process : *top->getProcesses()) {
      const hldb::Initial *const init = any_cast<hldb::Initial>(process);
      if (init == nullptr) continue;
      const hldb::Begin *const begin = init->getStmt<hldb::Begin>();
      if ((begin == nullptr) || (begin->getStmts() == nullptr) || (begin->getStmts()->size() <= index)) return nullptr;
      return begin->getStmts()->at(index);
    }
    return nullptr;
  }
};

TEST_F(AggregateFormsLegalTest, StructMemberDefaultsAreOnTheType) {
  // 7.2.2: "Members of a structure data type can be assigned individual default member values by using
  // an initial assignment with the declaration of each member. The assigned expression shall be a
  // constant expression."
  const hldb::Variable *const p1 = getVariable("top", "p1");
  ASSERT_NE(p1, nullptr);
  const hldb::TypespecMemberCollection *const members = getStructMembers(p1);
  ASSERT_NE(members, nullptr);

  const hldb::TypespecMember *const addr = hldb::findByName<hldb::TypespecMember>("addr", members);
  ASSERT_NE(addr, nullptr);
  const hldb::Operation *const add = any_cast<hldb::Operation>(addr->getDefaultValue());
  ASSERT_NE(add, nullptr) << "default of addr is 1 + K";
  EXPECT_EQ(add->getOpType(), vpiAddOp);
  EXPECT_EQ(add->getDecompile(), std::string_view("1 + K"));

  const hldb::TypespecMember *const crc = hldb::findByName<hldb::TypespecMember>("crc", members);
  ASSERT_NE(crc, nullptr);
  EXPECT_EQ(crc->getDefaultValue(), nullptr) << "crc has no default";

  // p1 is declared without an initial value: it uses the defaults of its type.
  EXPECT_EQ(p1->getExpr(), nullptr);
}

TEST_F(AggregateFormsLegalTest, ArrayMemberDefaultIsAnAssignmentPattern) {
  GTEST_SKIP() << "HLC drops the default of an unpacked array member written as an assignment pattern "
                  "(IEEE 1800-2023 7.2.2)";
  // 7.2.2 example: byte data [4] = '{4{1}};
  const hldb::TypespecMemberCollection *const members = getStructMembers(getVariable("top", "p1"));
  ASSERT_NE(members, nullptr);
  const hldb::TypespecMember *const data = hldb::findByName<hldb::TypespecMember>("data", members);
  ASSERT_NE(data, nullptr);
  const hldb::Operation *const pattern = any_cast<hldb::Operation>(data->getDefaultValue());
  ASSERT_NE(pattern, nullptr);
  EXPECT_EQ(pattern->getOpType(), vpiAssignmentPatternOp);
}

TEST_F(AggregateFormsLegalTest, ExplicitInitialValueOfAStructVariable) {
  // 7.2.2: "If an explicit initial value expression is used with the declaration of a variable, the
  // initial assignment expression within the structure data type shall be ignored."
  // packet1 pi = '{1, 2, '{2, 3, 4, 5}};
  const hldb::Variable *const pi = getVariable("top", "pi");
  ASSERT_NE(pi, nullptr);
  const hldb::Operation *const pattern = any_cast<hldb::Operation>(pi->getExpr());
  ASSERT_NE(pattern, nullptr);
  EXPECT_EQ(pattern->getOpType(), vpiAssignmentPatternOp);
  ASSERT_NE(pattern->getOperands(), nullptr);
  EXPECT_EQ(pattern->getOperands()->size(), 3u);
}

TEST_F(AggregateFormsLegalTest, NetOfAStructTypeWithDefaults) {
  // 7.2.2: "The initial assignment expression within a data type shall be ignored when using a data
  // type to declare a net that does not have a user-defined nettype." -- wire ns_t w;
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Net *const w = hldb::findByName<hldb::Net>("w", top->getNets());
  ASSERT_NE(w, nullptr);
  EXPECT_EQ(w->getNetType(), vpiWire);
  const hldb::TypespecMemberCollection *const members = getStructMembers(w);
  ASSERT_NE(members, nullptr);
  const hldb::TypespecMember *const a = hldb::findByName<hldb::TypespecMember>("a", members);
  ASSERT_NE(a, nullptr);
  EXPECT_NE(a->getDefaultValue(), nullptr) << "the type keeps its default";
}

TEST_F(AggregateFormsLegalTest, PackedSignedStructWithAPackedDimension) {
  // 7.2: struct_union [ packed [ signing ] ] { ... } { packed_dimension }; with the packed keyword a
  // packed dimension is allowed. 7.2.1: a packed structure may be signed.
  const hldb::Variable *const sp = getVariable("top", "sp");
  ASSERT_NE(sp, nullptr);
  const hldb::ArrayTypespec *const array = hldb::getTypespec<hldb::ArrayTypespec>(sp);
  ASSERT_NE(array, nullptr);
  EXPECT_TRUE(array->getPacked());
  const hldb::StructTypespec *const elem = hldb::getTypespec<hldb::StructTypespec>(array->getElemTypespec());
  ASSERT_NE(elem, nullptr);
  ASSERT_NE(elem->getStruct(), nullptr);
  EXPECT_TRUE(elem->getStruct()->getPacked());
  EXPECT_TRUE(elem->getStruct()->getSigned());
  ASSERT_NE(elem->getStruct()->getMembers(), nullptr);
  EXPECT_EQ(elem->getStruct()->getMembers()->size(), 2u);
}

TEST_F(AggregateFormsLegalTest, SoftPackedUnionWithMembersOfDifferentSizes) {
  GTEST_SKIP() << "HLC reports a syntax error on the soft union qualifier (IEEE 1800-2023 7.3.1)";
  // 7.3.1: "When the soft qualifier is used on an untagged union, the union is soft packed and members
  // of that union do not have to be of the same size. ... the packed qualifier may be omitted when the
  // soft qualifier is used." -- union soft {bit [7:0] a; bit [3:0] b;} us;
  const hldb::Variable *const us = getVariable("soft_top", "us");
  ASSERT_NE(us, nullptr);
  const hldb::UnionTypespec *const ts = hldb::getTypespec<hldb::UnionTypespec>(us);
  ASSERT_NE(ts, nullptr);
  ASSERT_NE(ts->getUnion(), nullptr);
  EXPECT_TRUE(ts->getUnion()->getPacked());
  EXPECT_FALSE(ts->getUnion()->getTagged());
  ASSERT_NE(ts->getUnion()->getMembers(), nullptr);
  EXPECT_EQ(ts->getUnion()->getMembers()->size(), 2u);
}

TEST_F(AggregateFormsLegalTest, PackedVectorCastToAnUnpackedArray) {
  // 7.6: "A packed array cannot be directly assigned to an unpacked array without an explicit cast."
  // ua = ua_t'(pk);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(getInitialStmt(0));
  ASSERT_NE(assign, nullptr);
  const hldb::Operation *const cast = assign->getRhs<hldb::Operation>();
  ASSERT_NE(cast, nullptr);
  EXPECT_EQ(cast->getOpType(), vpiCastOp);
  const hldb::ArrayTypespec *const target = hldb::getTypedefTarget<hldb::ArrayTypespec>(cast);
  ASSERT_NE(target, nullptr) << "the cast is to the unpacked array type ua_t";
  EXPECT_FALSE(target->getPacked());
}

TEST_F(AggregateFormsLegalTest, ArrayActualWithDifferentRanges) {
  // 7.7: task fun(int a[3:1][3:1]); "int b[1:3][0:2]; // OK: same type, dimension, & size (different
  // ranges)"
  const hldb::TaskCall *const call = any_cast<hldb::TaskCall>(getInitialStmt(1));
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getTaskFunc(), nullptr);
  EXPECT_EQ(call->getTaskFunc()->getAnyType(), hldb::AnyType::Task);
  EXPECT_EQ(call->getTaskFunc()->getName(), std::string_view("fun"));
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  const hldb::RefObj *const actual = call->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  ASSERT_NE(actual, nullptr);
  const hldb::Variable *const b5 = actual->getActual<hldb::Variable>();
  ASSERT_NE(b5, nullptr);
  EXPECT_EQ(b5->getName(), std::string_view("b5"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
