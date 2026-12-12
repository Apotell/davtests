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

// Tests for tests/Google/generic/class/class_test_52.sv (tags: 6.15 8.3)
//   15: class uvm_sequence_item;
//   16: endclass
//   17: class how_wide #(type DT=int) extends uvm_sequence_item;
//   18:   localparam Max_int = {$bits(DT) - 1{1'b1}};
//   19:   localparam Min_int = {$bits(int) - $bits(DT){1'b1}};
//   20: endclass
//   21:
//   22: module test;
//   23: endmodule
//
// IEEE 1800-2023 Sec 8.25, 6.20.3: how_wide is parameterized by the type parameter DT, whose
// default is int. Sec 8.13: how_wide extends the (unparameterized) class uvm_sequence_item. Sec
// 6.20.4, A.1.9: Max_int and Min_int are localparams of how_wide whose values are replications
// (Sec 11.4.12.1) of 1'b1, with multipliers '$bits(DT) - 1' and '$bits(int) - $bits(DT)' that
// depend on DT (Sec 20.6.2). how_wide is never used, so no specialization exists and the
// multipliers are not evaluated for any DT (with the default DT = int the multiplier of Min_int
// would be 0, which Sec 11.4.12.1 only allows inside a larger concatenation). Both classes are
// declared outside any other scope, so they belong to the compilation-unit scope (Sec 3.12.1).
//
// Checked:
//   - uvm_sequence_item is a class definition of the compilation unit, extending nothing
//   - how_wide is a class definition of the compilation unit, not a specialization
//   - how_wide extends uvm_sequence_item, and is listed among its derived classes
//   - DT is an overridable type parameter of how_wide, with the default type int
//   - Max_int is a localparam replicating 1'b1 '$bits(DT) - 1' times, '$bits(DT)' naming DT
//   - Min_int is a localparam replicating 1'b1 '$bits(int) - $bits(DT)' times, in that operand order
//   - the file compiles without errors

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/extends.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/parameter.h>
#include <hldb/ref_typespec.h>
#include <hldb/sys_func_call.h>
#include <hldb/type_parameter.h>
#include <hldb/unit.h>
#include <hldb/vpi_user.h>

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <vector>

namespace hlc {

class ClassTest52Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_52.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // A class definition of the compilation unit (findByDefName skips specializations).
  static const hldb::ClassDefn *getClass(std::string_view defName) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(defName, m_unit->getClassDefns());
  }

  static const hldb::TypeParameter *getDT() {
    const hldb::ClassDefn *const cls = getClass("how_wide");
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::TypeParameter>("DT", cls->getParameters());
  }

  static const hldb::Parameter *getLocalparam(std::string_view name) {
    const hldb::ClassDefn *const cls = getClass("how_wide");
    return (cls == nullptr) ? nullptr : hldb::findByName<hldb::Parameter>(name, cls->getParameters());
  }

  // The type whose size the '$bits(...)' call `expr` takes, or nullptr when `expr` is not a
  // '$bits' call with one argument.
  static const hldb::Any *getBitsArgument(const hldb::Any *expr) {
    const hldb::SysFuncCall *const call = any_cast<hldb::SysFuncCall>(expr);
    if ((call == nullptr) || (call->getName() != std::string_view("$bits"))) return nullptr;
    const hldb::NamedArgumentCollection *const args = call->getArguments();
    if ((args == nullptr) || (args->size() != 1)) return nullptr;
    return hldb::getActual(args->front()->getHighConn());
  }

  // The elements of the concatenation replicated by multiple concatenation `repl`: the operands
  // after the multiplier (operand 0), looking through a single nested concatenation operand.
  static std::vector<const hldb::Any *> getReplicatedElements(const hldb::Operation *repl) {
    std::vector<const hldb::Any *> elements;
    const hldb::AnyCollection *const operands = repl->getOperands();
    if ((operands == nullptr) || (operands->size() < 2)) return elements;
    if (const hldb::Operation *const concat = any_cast<hldb::Operation>(operands->back());
        (operands->size() == 2) && (concat != nullptr) && (concat->getOpType() == vpiConcatOp)) {
      if (concat->getOperands() != nullptr) {
        for (const hldb::Any *const element : *concat->getOperands()) elements.emplace_back(element);
      }
      return elements;
    }
    for (size_t i = 1; i < operands->size(); ++i) elements.emplace_back(operands->at(i));
    return elements;
  }

  // Checks localparam `name` is a replication of 1'b1 and returns its multiplier, which is a
  // subtraction, through `subOperands`.
  static void checkReplicationOfOne(std::string_view name, const hldb::AnyCollection **subOperands) {
    *subOperands = nullptr;
    const hldb::Parameter *const param = getLocalparam(name);
    ASSERT_NE(param, nullptr) << "localparam '" << name << "' not found in how_wide";
    EXPECT_TRUE(param->getLocalParam()) << "'" << name << "' is declared 'localparam' (Sec 6.20.4)";
    const hldb::Operation *const repl = param->getExpr<hldb::Operation>();
    ASSERT_NE(repl, nullptr) << "the value of " << name << " is a replication";
    EXPECT_EQ(repl->getOpType(), vpiMultiConcatOp);
    ASSERT_NE(repl->getOperands(), nullptr);
    ASSERT_GE(repl->getOperands()->size(), 2u) << "a multiplier and the replicated concatenation";

    const std::vector<const hldb::Any *> elements = getReplicatedElements(repl);
    ASSERT_EQ(elements.size(), 1u) << "the replicated concatenation is {1'b1}";
    const hldb::Constant *const bit = any_cast<hldb::Constant>(elements.front());
    ASSERT_NE(bit, nullptr);
    EXPECT_EQ(bit->getDecompile(), std::string_view("1'b1"));
    EXPECT_EQ(bit->getSize(), 1);

    const hldb::Operation *const multiplier = any_cast<hldb::Operation>(repl->getOperands()->at(0));
    ASSERT_NE(multiplier, nullptr) << "the multiplier of " << name << " is a subtraction";
    EXPECT_EQ(multiplier->getOpType(), vpiSubOp);
    ASSERT_NE(multiplier->getOperands(), nullptr);
    ASSERT_EQ(multiplier->getOperands()->size(), 2u);
    *subOperands = multiplier->getOperands();
  }
};

TEST_F(ClassTest52Test, UvmSequenceItemDefinition) {
  const hldb::ClassDefn *const base = getClass("uvm_sequence_item");
  ASSERT_NE(base, nullptr) << "class uvm_sequence_item not found in the compilation unit";
  EXPECT_EQ(hldb::getCompilationUnit(base), m_unit);
  EXPECT_FALSE(base->getIsSpecialization());
  EXPECT_EQ(base->getExtends(), nullptr) << "uvm_sequence_item has no 'extends' clause";
  EXPECT_TRUE((base->getParameters() == nullptr) || base->getParameters()->empty())
      << "uvm_sequence_item has no parameters";
}

TEST_F(ClassTest52Test, HowWideDefinition) {
  const hldb::ClassDefn *const cls = getClass("how_wide");
  ASSERT_NE(cls, nullptr) << "class how_wide not found in the compilation unit";
  EXPECT_EQ(cls->getDefName(), std::string_view("how_wide"));
  EXPECT_EQ(hldb::getCompilationUnit(cls), m_unit);
  EXPECT_FALSE(cls->getIsSpecialization());
  EXPECT_EQ(cls->getSpecializedFrom(), nullptr);
  EXPECT_FALSE(cls->getVirtual());
  ASSERT_NE(cls->getParameters(), nullptr);
  EXPECT_EQ(cls->getParameters()->size(), 3u) << "DT, Max_int and Min_int";
}

TEST_F(ClassTest52Test, HowWideExtendsUvmSequenceItem) {
  const hldb::ClassDefn *const cls = getClass("how_wide");
  const hldb::ClassDefn *const base = getClass("uvm_sequence_item");
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(base, nullptr);
  const hldb::Extends *const extends = cls->getExtends();
  ASSERT_NE(extends, nullptr) << "how_wide has an 'extends' clause";
  const hldb::RefTypespecCollection *const types = extends->getClassTypespecs();
  ASSERT_NE(types, nullptr);
  ASSERT_EQ(types->size(), 1u) << "a class extends exactly one class (Sec 8.13)";
  const hldb::ClassTypespec *const ct = hldb::getActual<hldb::ClassTypespec>(types->front());
  ASSERT_NE(ct, nullptr);
  EXPECT_EQ(ct->getDefName(), std::string_view("uvm_sequence_item"));
  EXPECT_EQ(ct->getClassDefn(), base);
  EXPECT_EQ(hldb::getBaseClass(cls), base);

  ASSERT_NE(base->getDerivedClasses(), nullptr);
  EXPECT_NE(std::find(base->getDerivedClasses()->cbegin(), base->getDerivedClasses()->cend(), cls),
            base->getDerivedClasses()->cend())
      << "how_wide is listed among the classes derived from uvm_sequence_item";
}

TEST_F(ClassTest52Test, DTIsTypeParameterDefaultingToInt) {
  const hldb::TypeParameter *const dt = getDT();
  ASSERT_NE(dt, nullptr) << "type parameter 'DT' not found in how_wide";
  EXPECT_FALSE(dt->getLocalParam()) << "'DT' is in the class's parameter port list";
  const hldb::Any *const def = hldb::getActual(dt->getExpr());
  ASSERT_NE(def, nullptr) << "'type DT=int' gives DT a default type";
  EXPECT_EQ(def->getAnyType(), hldb::AnyType::IntTypespec);
}

TEST_F(ClassTest52Test, MaxIntReplicatesBitsOfDTMinusOne) {
  const hldb::AnyCollection *subOperands = nullptr;
  checkReplicationOfOne("Max_int", &subOperands);
  if (HasFatalFailure()) return;
  ASSERT_NE(subOperands, nullptr);
  const hldb::Any *const bitsOf = getBitsArgument(subOperands->at(0));
  ASSERT_NE(bitsOf, nullptr) << "the minuend is '$bits(DT)'";
  ASSERT_NE(getDT(), nullptr);
  EXPECT_EQ(bitsOf, getDT()) << "'DT' in '$bits(DT)' is the type parameter of how_wide";
  const hldb::Constant *const one = any_cast<hldb::Constant>(subOperands->at(1));
  ASSERT_NE(one, nullptr) << "the subtrahend is the constant 1";
  EXPECT_EQ(one->getDecompile(), std::string_view("1"));
}

TEST_F(ClassTest52Test, MinIntReplicatesBitsOfIntMinusBitsOfDT) {
  const hldb::AnyCollection *subOperands = nullptr;
  checkReplicationOfOne("Min_int", &subOperands);
  if (HasFatalFailure()) return;
  ASSERT_NE(subOperands, nullptr);
  const hldb::Any *const minuend = getBitsArgument(subOperands->at(0));
  ASSERT_NE(minuend, nullptr) << "the minuend is '$bits(int)'";
  EXPECT_EQ(minuend->getAnyType(), hldb::AnyType::IntTypespec);
  const hldb::Any *const subtrahend = getBitsArgument(subOperands->at(1));
  ASSERT_NE(subtrahend, nullptr) << "the subtrahend is '$bits(DT)'";
  ASSERT_NE(getDT(), nullptr);
  EXPECT_EQ(subtrahend, getDT()) << "'DT' in '$bits(DT)' is the type parameter of how_wide";
}

TEST_F(ClassTest52Test, CompilerReportsNoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
