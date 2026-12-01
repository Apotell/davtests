/*
 Copyright 2026 Apotell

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

// Constant evaluation of parameter references and selects with hldb::ExprEval, over the compiled model of
// tests/ExprEvalReduce/dut.sv. Each test reduces the value (Parameter::getExpr()) of the localparam named
// after it and checks the resulting Constant.
//
// A test that is commented out (with the matching localparam in dut.sv) is a disabled case, or a case that
// is not valid SystemVerilog; its comment says which.

#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/parameter.h>
#include <hldb/task_func.h>
#include <hldb/typespec.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {
namespace {

// Resolves names for the evaluator from the parameters and functions of one module.
class ModuleObjectProvider final : public hldb::ObjectProvider {
 public:
  explicit ModuleObjectProvider(const hldb::Module *module) : m_module(module) {}

  const hldb::Any *getObject(std::string_view name, const hldb::Any *, const hldb::Any *, bool) final {
    return hldb::findByName<hldb::Any>(name, m_module->getParameters());
  }
  const hldb::TaskFunc *getTaskFunc(std::string_view name, const hldb::Any *, const hldb::Any *, bool) final {
    return hldb::findByName<hldb::TaskFunc>(name, m_module->getTaskFuncs());
  }
  hldb::Any *getValue(std::string_view name, const hldb::Any *, const hldb::Any *, bool) final {
    return hldb::findByName<hldb::Any>(name, m_module->getParameters());
  }

 private:
  const hldb::Module *const m_module;
};

}  // namespace

class ExprEvalReduceTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "ExprEvalReduce.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Reduces the value of localparam `name` of module top; nullptr (with a failure) when it does not reduce
  // to a Constant.
  static const hldb::Constant *reduce(std::string_view name) {
    const hldb::Module *const top =
        (m_design == nullptr) ? nullptr : hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
    if (top == nullptr) {
      ADD_FAILURE() << "module 'top' not found";
      return nullptr;
    }
    const hldb::Parameter *const parameter = hldb::findByName<hldb::Parameter>(name, top->getParameters());
    if ((parameter == nullptr) || (parameter->getExpr() == nullptr)) {
      ADD_FAILURE() << "localparam '" << name << "' not found or has no value";
      return nullptr;
    }
    ModuleObjectProvider provider(top);
    hldb::ExprEval evaluator(&provider, true);
    hldb::Expr *result = nullptr;
    if (!evaluator.reduceExpr(parameter->getExpr(), parameter, &result, true)) {
      ADD_FAILURE() << "the value of '" << name << "' does not reduce";
      return nullptr;
    }
    const hldb::Constant *const constant = any_cast<hldb::Constant>(result);
    if (constant == nullptr) ADD_FAILURE() << "the value of '" << name << "' does not reduce to a constant";
    return constant;
  }
};

// localparam int a = 42; ReduceRefObjResolvesConstant = a
TEST_F(ExprEvalReduceTest, ReduceRefObjResolvesConstant) {
  const hldb::Constant *const constant = reduce("ReduceRefObjResolvesConstant");
  ASSERT_NE(constant, nullptr);
  EXPECT_EQ(constant->getDecompile(), std::string_view("42"));
  const hldb::Typespec *const typespec = hldb::getResolvedTypespec(constant);
  ASSERT_NE(typespec, nullptr);
  EXPECT_EQ(hldb::AnyTypeName(typespec->getAnyType()), hldb::AnyTypeName(hldb::AnyType::IntTypespec));
  EXPECT_TRUE(hldb::getSigned(typespec));
}

// Not valid SystemVerilog: a value parameter cannot be set to an expression with hierarchical names
// (Sec 6.20.2). See dut.sv.
// TEST_F(ExprEvalReduceTest, HierPathSimpleConstant) {
//   const hldb::Constant *const constant = reduce("HierPathSimpleConstant");
//   ASSERT_NE(constant, nullptr);
//   EXPECT_EQ(constant->getDecompile(), std::string_view("10"));
//   const hldb::Typespec *const typespec = hldb::getResolvedTypespec(constant);
//   ASSERT_NE(typespec, nullptr);
//   EXPECT_EQ(hldb::AnyTypeName(typespec->getAnyType()), hldb::AnyTypeName(hldb::AnyType::IntTypespec));
//   EXPECT_TRUE(hldb::getSigned(typespec));
// }

// Disabled case.
// TEST_F(ExprEvalReduceTest, PartSelect_ConstantVector) {
//   const hldb::Constant *const constant = reduce("PartSelect_ConstantVector");
//   ASSERT_NE(constant, nullptr);
//   EXPECT_EQ(constant->getValue(), std::string_view("1100"));
//   EXPECT_EQ(constant->getConstType(), vpiBinaryConst);
//   EXPECT_EQ(constant->getSize(), 4);
//   EXPECT_EQ(constant->getDecompile(), std::string_view("1100"));
// }

// Disabled case.
// TEST_F(ExprEvalReduceTest, IndexedPartSelect_ConstantVector) {
//   const hldb::Constant *const pos = reduce("IndexedPartSelect_ConstantVector_Pos");
//   ASSERT_NE(pos, nullptr);
//   EXPECT_EQ(pos->getValue(), std::string_view("100"));
//   EXPECT_EQ(pos->getConstType(), vpiBinaryConst);
//   EXPECT_EQ(pos->getSize(), 3);
//   EXPECT_EQ(pos->getDecompile(), std::string_view("100"));
//   const hldb::Constant *const neg = reduce("IndexedPartSelect_ConstantVector_Neg");
//   ASSERT_NE(neg, nullptr);
//   EXPECT_EQ(neg->getValue(), std::string_view("110"));
//   EXPECT_EQ(neg->getConstType(), vpiBinaryConst);
//   EXPECT_EQ(neg->getSize(), 3);
//   EXPECT_EQ(neg->getDecompile(), std::string_view("110"));
// }

// Disabled case.
// TEST_F(ExprEvalReduceTest, VarSelect_Concat) {
//   const hldb::Constant *const constant = reduce("VarSelect_Concat");
//   ASSERT_NE(constant, nullptr);
//   EXPECT_EQ(constant->getValue(), std::string_view("20"));
//   EXPECT_EQ(constant->getConstType(), vpiDecConst);
// }

// localparam logic [7:0] vec_bs = 8'b10101010; BitSelect_LogicVector = vec_bs[2]
TEST_F(ExprEvalReduceTest, BitSelect_LogicVector) {
  const hldb::Constant *const constant = reduce("BitSelect_LogicVector");
  ASSERT_NE(constant, nullptr);
  EXPECT_EQ(constant->getValue(), std::string_view("0"));
  EXPECT_EQ(constant->getConstType(), vpiBinaryConst);
  EXPECT_EQ(constant->getSize(), 1);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
