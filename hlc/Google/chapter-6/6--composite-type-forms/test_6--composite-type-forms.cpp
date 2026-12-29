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

// Tests for 6--composite-type-forms.sv: four data type forms of the standard, and one override that
// breaks a restricted type parameter.
//
// Checked:
//   - 6.19, Syntax 6-5: a packed dimension after the braces of an enum declares a packed array of
//     the enum type
//   - 6.23, 6.24.1: a type reference as the casting type of a static cast
//   - 6.25, 8.25.1: a type selected from a class specialization (C#(8)::word_t)
//   - 6.20.3: "type enum ET" restricts ET to enum types; overriding it with int is an error
//
// HLC does not parse "parameter type enum" today, and the syntax error hides the rest of the file:
// every test is skipped with the reason and asserts what the standard requires.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/assignment.h>
#include <hldb/design.h>
#include <hldb/enum_typespec.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/type_parameter.h>
#include <hldb/variable.h>

#include <string_view>

namespace hlc {

class CompositeTypeFormsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6--composite-type-forms.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  static const hldb::Variable *getVariable(std::string_view name) {
    const hldb::Module *const top = getModule("top");
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, top->getVariables());
  }
};

TEST_F(CompositeTypeFormsTest, PackedArrayOfAnEnum) {
  GTEST_SKIP() << "HLC rejects a packed dimension after the braces of an enum declaration (IEEE 1800-2023 6.19)";
  // Syntax 6-5: "data_type ::= ... | enum [ enum_base_type ] { enum_name_declaration
  // { , enum_name_declaration } } { packed_dimension }"; 7.4.1: "Packed arrays can be made of only
  // the single bit data types (bit, logic, reg), enumerated types, ..." -- enum bit {BA, BB} [3:0] pe4;
  const hldb::ArrayTypespec *const ts = hldb::getTypespec<hldb::ArrayTypespec>(getVariable("pe4"));
  ASSERT_NE(ts, nullptr);
  EXPECT_TRUE(ts->getPacked());
  EXPECT_NE(hldb::getTypespec<hldb::EnumTypespec>(ts->getElemTypespec()), nullptr);
}

TEST_F(CompositeTypeFormsTest, TypeReferenceAsCastingType) {
  GTEST_SKIP() << "HLC rejects a type reference as the casting type of a static cast (IEEE 1800-2023 6.23)";
  // A.8.4 footnote: "It shall be legal to use a type_reference constant_primary as the casting_type
  // in a static cast."; 6.23: "c = type(i+3)'(v[15:0]);" -- initial c8 = type(c8)'(a4);
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getProcesses(), nullptr);
  ASSERT_EQ(top->getProcesses()->size(), 1u);
  const hldb::Assignment *const assignment = any_cast<hldb::Assignment>(top->getProcesses()->front()->getStmt());
  ASSERT_NE(assignment, nullptr);
  const hldb::Operation *const cast = any_cast<hldb::Operation>(assignment->getRhs());
  ASSERT_NE(cast, nullptr);
  EXPECT_EQ(cast->getOpType(), vpiCastOp);
  EXPECT_NE(hldb::getResolvedTypespec<hldb::LogicTypespec>(cast), nullptr);
}

TEST_F(CompositeTypeFormsTest, TypeOfAClassSpecialization) {
  GTEST_SKIP() << "HLC does not resolve a type selected from a class specialization, C#(8)::word_t "
                  "(IEEE 1800-2023 6.25)";
  // 6.25: "Parameterized data types are implemented through the use of type definitions in
  // parameterized classes", e.g. "C#(t_t0,3)::t_vector v0;" -- pc #(8)::word_t pw; is logic [7:0].
  const hldb::LogicTypespec *const ts = hldb::getResolvedTypespec<hldb::LogicTypespec>(getVariable("pw"));
  ASSERT_NE(ts, nullptr);
  ASSERT_NE(ts->getRanges(), nullptr);
  EXPECT_EQ(ts->getRanges()->size(), 1u);
}

TEST_F(CompositeTypeFormsTest, RestrictedTypeParameter) {
  GTEST_SKIP() << "HLC does not parse a type parameter restricted with enum (IEEE 1800-2023 6.20.3)";
  // 6.20.3: "a type parameter declaration may restrict its valid types by including the basic data
  // type enum ... before the type parameter identifier" -- parameter type enum ET = e_t
  const hldb::Module *const pe = getModule("pe");
  ASSERT_NE(pe, nullptr);
  EXPECT_NE(hldb::findByName<hldb::TypeParameter>("ET", pe->getParameters()), nullptr);
  // "It shall be an error if the type parameter is assigned a type definition that does not conform
  // to the specified basic data type." -- pe #(.ET(int)) u_bad();
  EXPECT_FALSE(findEvents(EventType::TypeParamKindMismatch, 39).empty());
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
