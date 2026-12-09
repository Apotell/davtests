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

// Tests for FuncStatic/dut.sv:
//   module automatic test();
//   function static integer accumulate1(input integer value);
//     static int acc = 1;
//     acc = acc + value;
//     return acc;
//   endfunction
//
//   function integer accumulate2(input integer value);
//     int acc = 1;
//     acc = acc + value;
//     return acc;
//   endfunction
//
//   localparam value1 = accumulate1(2);
//   localparam value2 = accumulate1(3);
//   localparam value3 = accumulate2(2);
//   localparam value4 = accumulate2(3);
//   endmodule
//
// What to check and why (IEEE 1800-2023, checked before any test code was
// written -- no .log file consulted for this file's expected shape):
//
//   Sec 6.21 "Automatic variables" / Sec 13.4.2 "Static and automatic
//   functions": "module automatic test();" declares the module with an
//   explicit "automatic" default lifetime, which governs the default
//   lifetime of items declared within it -- including subroutines that
//   omit their own lifetime keyword.
//
//   "accumulate1" explicitly says "function static", so it must be
//   static (getAutomatic() == false) regardless of the module's automatic
//   default -- an explicit subroutine lifetime always overrides the
//   enclosing default. Its local "static int acc = 1;" is likewise
//   explicitly static (getAutomatic() == false on the Variable),
//   redundant with the function's own static lifetime but legal.
//
//   "accumulate2" has NO lifetime keyword at all ("function integer
//   accumulate2(...)"), so per Sec 13.4.2 it inherits the enclosing
//   module's default lifetime -- since "test" is declared "module
//   automatic", accumulate2 should default to automatic (getAutomatic()
//   == true). Its local "int acc = 1;" (also no lifetime keyword) should
//   likewise default to automatic within an automatic function.
//
//   Sec 6.11: "integer" is a 4-state, non-net, 32-bit type, so both
//   functions' return typespecs and "value"/"acc" should resolve to
//   IntegerTypespec (accumulate1/accumulate2's return and IODecl) or
//   IntTypespec ("acc" is declared "int", not "integer").
//
//   Sec 13.4.1: each function body is "decl; assign; return;" (three
//   statements), so getStmt() should be a Begin with one Variable ("acc")
//   and three statements: the "acc" declaration, the accumulating
//   Assignment, and a ReturnStmt referencing "acc" -- matching the shape
//   already established by 13.4.2--function-static.cpp for a single
//   static function; here the same shape is checked for TWO functions
//   with opposite explicit/inherited lifetimes.
//
// What is NOT checked and why:
//   - the runtime-accumulated values of "value1".."value4" are a
//     simulation/elaboration-time concern; only that each Parameter's
//     value resolves back to the right function via a FuncCall (or, if
//     folded, is documented leniently) is checked.

#include <hlc/Common/Session.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/int_typespec.h>
#include <hldb/integer_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/param_assign.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class FuncStaticTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "FuncStatic.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("test", m_design->getAllModules()); }

  static const hldb::Function *getFunc(std::string_view name) {
    const hldb::Module *const top = getTop();
    if (top == nullptr || top->getTaskFuncs() == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>(name, top->getTaskFuncs());
  }
};

TEST_F(FuncStaticTest, ModuleExistsAndIsAutomatic) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  EXPECT_TRUE(top->getAutomatic()) << "'module automatic test();' should set the module's default lifetime";
}

TEST_F(FuncStaticTest, BothFunctionsExistWithOneIntegerInputEach) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getTaskFuncs(), nullptr);
  ASSERT_EQ(top->getTaskFuncs()->size(), 2u);
  for (std::string_view name : {"accumulate1", "accumulate2"}) {
    const hldb::Function *const fn = getFunc(name);
    ASSERT_NE(fn, nullptr) << "function '" << name << "' not found";
    const hldb::RefTypespec *const rts = fn->getReturn();
    ASSERT_NE(rts, nullptr);
    EXPECT_NE(rts->getActual<hldb::IntegerTypespec>(), nullptr) << "'function integer' should be IntegerTypespec";
    ASSERT_NE(fn->getIODecls(), nullptr);
    ASSERT_EQ(fn->getIODecls()->size(), 1u);
    EXPECT_EQ(fn->getIODecls()->at(0)->getName(), "value");
    EXPECT_EQ(fn->getIODecls()->at(0)->getDirection(), vpiInput);
  }
}

// function static integer accumulate1(...): explicit static, overrides
// the module's automatic default.
TEST_F(FuncStaticTest, Accumulate1IsExplicitlyStaticWithStaticLocalAcc) {
  const hldb::Function *const accumulate1 = getFunc("accumulate1");
  ASSERT_NE(accumulate1, nullptr);
  EXPECT_FALSE(accumulate1->getAutomatic())
      << "'function static' must override the enclosing module's automatic default";

  // IEEE 1800-2023 37.12, Note 5: 'static int acc = 1;' is a declaration of
  // the function's own scope; the unnamed begin holds only the statements.
  // Each formal argument is also held by a Variable in this scope (37.13), as is the implicit
  // return variable (13.4.1); 'acc' is the only local.
  ASSERT_NE(accumulate1->getVariables(), nullptr);
  ASSERT_NE(accumulate1->getIODecls(), nullptr);
  for (const hldb::IODecl *const ioDecl : *accumulate1->getIODecls()) {
    EXPECT_NE(hldb::findByName<hldb::Variable>(ioDecl->getName(), accumulate1->getVariables()), nullptr)
        << "37.13: the formal argument '" << ioDecl->getName() << "' should have a Variable in the function's scope";
  }
  // 13.4.1: a nonvoid function implicitly declares a variable with its own name and its
  // return type; static like the function.
  const hldb::Variable *const retVar = hldb::findByName<hldb::Variable>("accumulate1", accumulate1->getVariables());
  ASSERT_NE(retVar, nullptr) << "implicit return variable 'accumulate1' (13.4.1)";
  EXPECT_EQ(retVar->getParent(), accumulate1);
  EXPECT_FALSE(retVar->getAutomatic()) << "the return variable of a static function is static";
  ASSERT_NE(retVar->getTypespec(), nullptr);
  EXPECT_NE(retVar->getTypespec()->getActual<hldb::IntegerTypespec>(), nullptr)
      << "the return variable has the return type 'integer'";

  uint32_t localCount = 0;
  for (const hldb::Variable *const var : *accumulate1->getVariables()) {
    if ((hldb::findByName<hldb::IODecl>(var->getName(), accumulate1->getIODecls()) == nullptr) && (var != retVar)) {
      ++localCount;
    }
  }
  ASSERT_EQ(localCount, 1u)
      << "the body declares exactly one local ('acc'), excluding the formals' Variables and the return variable";
  const hldb::Variable *const acc = hldb::findByName<hldb::Variable>("acc", accumulate1->getVariables());
  ASSERT_NE(acc, nullptr);
  EXPECT_FALSE(acc->getAutomatic()) << "'static int acc' must be explicitly static";
  const hldb::RefTypespec *const accRts = acc->getTypespec();
  ASSERT_NE(accRts, nullptr);
  EXPECT_NE(accRts->getActual<hldb::IntTypespec>(), nullptr) << "'int acc' should resolve to IntTypespec";
  const hldb::Constant *const init = acc->getExpr<hldb::Constant>();
  ASSERT_NE(init, nullptr);
  EXPECT_EQ(init->getDecompile(), "1");

  const hldb::Begin *const body = accumulate1->getStmt<hldb::Begin>();
  ASSERT_NE(body, nullptr);
  ASSERT_NE(body->getStmts(), nullptr);
  ASSERT_EQ(body->getStmts()->size(), 2u);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(body->getStmts()->at(0));
  ASSERT_NE(assign, nullptr) << "'acc = acc + value;' should be an Assignment";
  const hldb::Operation *const rhs = assign->getRhs<hldb::Operation>();
  ASSERT_NE(rhs, nullptr);
  EXPECT_EQ(rhs->getOpType(), vpiAddOp);
  const hldb::ReturnStmt *const ret = any_cast<hldb::ReturnStmt>(body->getStmts()->at(1));
  ASSERT_NE(ret, nullptr);
  const hldb::RefObj *const retExpr = ret->getCondition<hldb::RefObj>();
  ASSERT_NE(retExpr, nullptr);
  EXPECT_EQ(retExpr->getName(), "acc");
  EXPECT_EQ(retExpr->getActual(), acc);
}

// function integer accumulate2(...): no lifetime keyword, should inherit
// the module's automatic default per Sec 13.4.2/6.21.
TEST_F(FuncStaticTest, Accumulate2InheritsAutomaticFromModuleDefault) {
  const hldb::Function *const accumulate2 = getFunc("accumulate2");
  ASSERT_NE(accumulate2, nullptr);
  EXPECT_TRUE(accumulate2->getAutomatic())
      << "a function with no lifetime keyword takes the default lifetime of 'module automatic test'";

  // As for accumulate1: the scope also holds a Variable per formal argument (37.13) and the
  // implicit return variable (13.4.1); 'acc' is the only local.
  ASSERT_NE(accumulate2->getVariables(), nullptr);
  const hldb::Variable *const retVar = hldb::findByName<hldb::Variable>("accumulate2", accumulate2->getVariables());
  ASSERT_NE(retVar, nullptr) << "implicit return variable 'accumulate2' (13.4.1)";
  EXPECT_TRUE(retVar->getAutomatic()) << "the return variable of an automatic function is automatic";

  uint32_t localCount = 0;
  for (const hldb::Variable *const var : *accumulate2->getVariables()) {
    if ((hldb::findByName<hldb::IODecl>(var->getName(), accumulate2->getIODecls()) == nullptr) && (var != retVar)) {
      ++localCount;
    }
  }
  ASSERT_EQ(localCount, 1u)
      << "the body declares exactly one local ('acc'), excluding the formals' Variables and the return variable";
  const hldb::Variable *const acc = hldb::findByName<hldb::Variable>("acc", accumulate2->getVariables());
  ASSERT_NE(acc, nullptr);
  EXPECT_TRUE(acc->getAutomatic())
      << "Sec 6.21: 'int acc' with no lifetime keyword takes the lifetime of its automatic function";
}

// localparam value1 = accumulate1(2); ... value4 = accumulate2(3);
TEST_F(FuncStaticTest, LocalParamsCallBothFunctionsWithDistinctArgs) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Function *const accumulate1 = getFunc("accumulate1");
  const hldb::Function *const accumulate2 = getFunc("accumulate2");
  ASSERT_NE(accumulate1, nullptr);
  ASSERT_NE(accumulate2, nullptr);
  ASSERT_NE(top->getParameters(), nullptr);

  struct Expectation {
    std::string_view paramName;
    const hldb::Function *fn;
    std::string_view arg;
  };
  const Expectation expectations[4] = {
      {"value1", accumulate1, "2"},
      {"value2", accumulate1, "3"},
      {"value3", accumulate2, "2"},
      {"value4", accumulate2, "3"},
  };
  for (const Expectation &expectation : expectations) {
    const hldb::Parameter *const pa = hldb::findByName<hldb::Parameter>(expectation.paramName, top->getParameters());
    ASSERT_NE(pa, nullptr) << "Parameter for '" << expectation.paramName << "' not found";
    // A module-level function is not a method (IEEE 1800-2023 8.2), so the call is a FuncCall.
    const hldb::FuncCall *const call = pa->getExpr<hldb::FuncCall>();
    ASSERT_NE(call, nullptr) << "'" << expectation.paramName << "' RHS should be a FuncCall";
    EXPECT_EQ(call->getTaskFunc<hldb::Function>(), expectation.fn);
    ASSERT_NE(call->getArguments(), nullptr);
    ASSERT_EQ(call->getArguments()->size(), 1u);
    const hldb::NamedArgument *const arg0 = call->getArguments()->at(0);
    ASSERT_NE(arg0, nullptr);
    const hldb::Constant *const arg = arg0->getHighConn<hldb::Constant>();
    ASSERT_NE(arg, nullptr);
    EXPECT_EQ(arg->getDecompile(), expectation.arg);
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
