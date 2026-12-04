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

// Test for tests/Google/chapter-26/26.2--package-decl.sv (tags: 26.2)
//
//   15: module top();
//   16:
//   17: endmodule
//   18:
//   19: package mypkg;
//   20:
//   21: function int add(int a, b);
//   22:   return a + b;
//   23: endfunction
//   24:
//   25: endpackage : mypkg
//
// IEEE 1800-2023:
//   - Sec 26.2 / Syntax 26-1: package_declaration with the end label mypkg;
//     a function declaration is a package_item.
//   - Sec 13.4: "int a, b" -- a formal argument with no direction is an input,
//     and b, with no data type of its own, inherits int from a. The return
//     type is int, a signed 32-bit type (Sec 6.11).
//   - Sec 13.4.1: the function implicitly declares a variable named add (its
//     return value); "return a + b;" returns the sum of the two arguments.
//   - Sec 13.4.2: a function declared in a package with no lifetime keyword
//     is static.
//   - Sec 23.3.1: packages are not instantiated and are not top-level
//     modules; top, never instantiated, is the only top-level module.
//
// Checked:
//   - no error is reported;
//   - the package mypkg and its end label;
//   - the function add: static, int return type, the input arguments a and b
//     of type int in order, the implicit return variable add, and the body
//     "return a + b" with both operands bound to the arguments;
//   - top is the only top-level module.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>

namespace hlc {

class PackageDeclTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "26.2--package-decl.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Package *getPackage() {
    return hldb::findByDefName<hldb::Package>("mypkg", m_design->getAllPackages());
  }

  static const hldb::Function *getAdd() {
    const hldb::Package *const pkg = getPackage();
    if (pkg == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>("add", pkg->getTaskFuncs());
  }
};

TEST_F(PackageDeclTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Lines 19-25.
TEST_F(PackageDeclTest, PackageMypkgIsDeclared) {
  const hldb::Package *const pkg = getPackage();
  ASSERT_NE(pkg, nullptr);
  EXPECT_EQ(pkg->getEndLabel(), std::string_view("mypkg"));
}

// Line 21: a function declared in the package.
TEST_F(PackageDeclTest, PackageDeclaresFunctionAdd) {
  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr) << "function add should be an item of mypkg";
  EXPECT_FALSE(add->getAutomatic()) << "a package function with no lifetime keyword is static (Sec 13.4.2)";
}

// Line 21: "function int add" -- the return type is int, signed (Sec 6.11).
TEST_F(PackageDeclTest, FunctionReturnsInt) {
  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr);
  ASSERT_NE(add->getReturn(), nullptr);
  const hldb::IntTypespec *const type = add->getReturn()->getActual<hldb::IntTypespec>();
  ASSERT_NE(type, nullptr) << "the return type should be int";
  EXPECT_TRUE(type->getSigned());
}

// Line 21: "(int a, b)" -- two inputs of type int, in order (Sec 13.4).
TEST_F(PackageDeclTest, FunctionHasTwoIntInputs) {
  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr);
  ASSERT_NE(add->getIODecls(), nullptr);
  ASSERT_EQ(add->getIODecls()->size(), 2u);
  const std::string_view expected[2] = {"a", "b"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::IODecl *const arg = add->getIODecls()->at(i);
    ASSERT_NE(arg, nullptr);
    EXPECT_EQ(arg->getName(), expected[i]);
    EXPECT_EQ(arg->getDirection(), vpiInput) << arg->getName() << ": no direction is written, so it is an input";
    EXPECT_NE(hldb::getTypespec<hldb::IntTypespec>(arg), nullptr)
        << arg->getName() << ": should be of type int (b inherits the type of a)";
  }
}

// Sec 13.4.1: the function name is also an implicit variable in the function.
TEST_F(PackageDeclTest, FunctionDeclaresImplicitReturnVariable) {
  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr);
  EXPECT_NE(hldb::findByName<hldb::Variable>("add", add->getVariables()), nullptr);
}

// Line 22: "return a + b;"
TEST_F(PackageDeclTest, FunctionReturnsSumOfArguments) {
  const hldb::Function *const add = getAdd();
  ASSERT_NE(add, nullptr);
  const hldb::ReturnStmt *const ret = add->getStmt<hldb::ReturnStmt>();
  ASSERT_NE(ret, nullptr) << "the body should be a return statement";
  const hldb::Operation *const sum = any_cast<hldb::Operation>(ret->getCondition());
  ASSERT_NE(sum, nullptr) << "the returned expression should be 'a + b'";
  EXPECT_EQ(sum->getOpType(), vpiAddOp);
  ASSERT_NE(sum->getOperands(), nullptr);
  ASSERT_EQ(sum->getOperands()->size(), 2u);
  const std::string_view expected[2] = {"a", "b"};
  for (size_t i = 0; i < 2; ++i) {
    const hldb::RefObj *const operand = any_cast<hldb::RefObj>(sum->getOperands()->at(i));
    ASSERT_NE(operand, nullptr);
    EXPECT_EQ(operand->getName(), expected[i]);
    ASSERT_NE(operand->getActual(), nullptr) << expected[i] << " should be bound";
    EXPECT_EQ(operand->getActual()->getParent(), add) << expected[i] << " should be bound to the argument of add";
  }
}

// Sec 23.3.1: the package is no top-level module; top is the only one.
TEST_F(PackageDeclTest, TopIsTheOnlyTopLevelModule) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(isTopLevel(top));
  EXPECT_EQ(getTopLevelCount(), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
