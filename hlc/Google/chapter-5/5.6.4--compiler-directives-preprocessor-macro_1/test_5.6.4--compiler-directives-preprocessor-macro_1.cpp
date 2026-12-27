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

// Validates that macros defined on the command line are substituted in the
// source text (IEEE 1800-2023 Sec 22.5.1).
//
// SV source:
//   17: module top();
//   18: int a = `VAR_1 + `VAR_2;
//   ...
//   27: endmodule
//
// The fixture's block comment asks for `:defines: VAR_1=2 VAR_2=5`; the
// command file passes them as +define+VAR_1=2+VAR_2=5. Each use is replaced by
// its macro text, so line 18 compiles as `int a = 2 + 5;`.
//
// HLDB structure:
//   SourceFile
//     vpiPreprocMacroInstance: VAR_1 (body "2"), VAR_2 (body "5"), both taken
//   Module top
//     Variable a
//       vpiExpr Operation add: Constant 2, Constant 5
//
// Not checked: the `:assert:` lines the fixture prints at simulation time.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/operation.h>
#include <hldb/preproc_macro_instance.h>
#include <hldb/source_file.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {

class CompilerDirectivesPreprocessorMacro1 : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "5.6.4--compiler-directives-preprocessor-macro_1.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::PreprocMacroInstance *findInstance(const hldb::Design *design, std::string_view name) {
  if ((design->getSourceFiles() == nullptr) || design->getSourceFiles()->empty()) return nullptr;
  return hldb::findByName<hldb::PreprocMacroInstance>(name, design->getSourceFiles()->at(0)->getPreprocMacroInstances());
}

static const hldb::Variable *findA(const hldb::Design *design) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", design->getAllModules());
  if (top == nullptr) return nullptr;
  return hldb::findByName<hldb::Variable>("a", top->getVariables());
}

// ----
// With both macros defined, the file compiles.
// ----
TEST_F(CompilerDirectivesPreprocessorMacro1, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// ----
// Sec 22.5.1: each use of a defined macro is replaced by its text.
// ----
TEST_F(CompilerDirectivesPreprocessorMacro1, Var1UseIsSubstituted) {
  const hldb::PreprocMacroInstance *const instance = findInstance(m_design, "VAR_1");
  ASSERT_NE(instance, nullptr) << "use of `VAR_1 not found";
  EXPECT_EQ(instance->getStartLine(), 18u);
  EXPECT_TRUE(instance->getTaken());
  EXPECT_EQ(instance->getBody(), std::string_view("2"));
}

TEST_F(CompilerDirectivesPreprocessorMacro1, Var2UseIsSubstituted) {
  const hldb::PreprocMacroInstance *const instance = findInstance(m_design, "VAR_2");
  ASSERT_NE(instance, nullptr) << "use of `VAR_2 not found";
  EXPECT_EQ(instance->getStartLine(), 18u);
  EXPECT_TRUE(instance->getTaken());
  EXPECT_EQ(instance->getBody(), std::string_view("5"));
}

// ----
// After substitution, line 18 is `int a = 2 + 5;`.
// ----
TEST_F(CompilerDirectivesPreprocessorMacro1, InitializerIsSumOfMacroValues) {
  const hldb::Variable *const a = findA(m_design);
  ASSERT_NE(a, nullptr) << "variable 'a' not found in module top";
  const hldb::Operation *const op = a->getExpr<hldb::Operation>();
  ASSERT_NE(a->getExpr(), nullptr) << "'a' has no initializer";
  ASSERT_NE(op, nullptr) << "the initializer of 'a' is not an operation";
  EXPECT_EQ(op->getOpType(), vpiAddOp);
  ASSERT_NE(op->getOperands(), nullptr);
  ASSERT_EQ(op->getOperands()->size(), 2u);
  const hldb::Constant *const lhs = any_cast<hldb::Constant>(op->getOperands()->at(0));
  const hldb::Constant *const rhs = any_cast<hldb::Constant>(op->getOperands()->at(1));
  ASSERT_NE(lhs, nullptr) << "the left operand is not a constant";
  ASSERT_NE(rhs, nullptr) << "the right operand is not a constant";
  EXPECT_EQ(lhs->getValue(), std::string_view("2"));
  EXPECT_EQ(rhs->getValue(), std::string_view("5"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
