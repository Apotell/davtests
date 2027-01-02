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

// ---------------------------------------------------------------------------
// SV source under test: tests/Google/chapter-18/18.17.7--value-passing-between-productions_0.sv
// (IEEE 1800-2023 18.17 randsequence, 18.17.7 "Value passing between productions")
//
//   /*
//   :name: value_passing_between_productions_0
//   :description: value passing in randsequence test
//   :tags: 18.17.7
//   */
//
//   function int F();
//       int x;
//       randsequence( main )
//         main : first second third;
//         first : add(10);
//         second : add(5);
//         third : add();
//         add (int y = 2) : { x = x + y; };
//       endsequence
//       return x;
//   endfunction
//
// ---------------------------------------------------------------------------
// WHAT WE HAVE TO CHECK (derived from the SV text + IEEE 1800-2023 only):
//   1. The file is legal -> no fatal/syntax/error (Syntax 18-19: 'add (int y = 2) : { x = x + y; };' declares a
//   production with a formal argument and a default; 'add(10)', 'add(5)', 'add()' pass data like a task call).
//   2. Function 'F' at compilation-unit scope: not a class method, returns
//      int, no argument, and its variables are the local 'int x'
//      and the implicit return variable 'F' (Sec 13.4.1).
//   3. The locals are not rand: vpiRandType == vpiNotRand (37.17 details
//      15/22: the value is one of vpiRand/vpiRandC/vpiNotRand).
//   4. F's body is exactly two statements in order: the randsequence
//      statement, then 'return x;' bound to the local x. The production code
//      blocks must NOT appear as plain statements of F.
//   5. 18.17: "All production identifiers are local to the scope" of the
//      randsequence -- main, first, second, third, add, y are not variables of F and not
//      compilation-unit subroutines.
//   6. 18.17.7: "Data can be passed down to a production": add(10), add(5) and
//      add() name the production add with their arguments; add declares the
//      input int y = 2, which its code block reads.
//
// CHECKED (TEST_F below):
//   - items 1 to 6.
//
// NOT CHECKED (and why):
//   - The rest of the productions (weights ':=', alternatives '|', repeat,
//     rand join): IEEE 1800-2023 Clause 37 defines NO VPI object for
//     randsequence. HLDB models it as an HLDB-only extension (rand_sequence,
//     production, rs_rule, production_call); only the parts that item 6 needs are read
//     through it.
//   - Run time: add runs with 10, 5 and the default 2, so F returns 17; F is
//     never called here (see _1).
// ---------------------------------------------------------------------------

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/extends.h>
#include <hldb/function.h>
#include <hldb/if_else.h>
#include <hldb/if_stmt.h>
#include <hldb/int_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/production.h>
#include <hldb/production_call.h>
#include <hldb/rand_sequence.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/return_stmt.h>
#include <hldb/rs_rule.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/task.h>
#include <hldb/tf_call.h>
#include <hldb/typespec.h>
#include <hldb/unit.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

#include <string_view>
#include <vector>

namespace {
// Top-level statements of a subroutine body (a multi-statement body may be wrapped in begin...end).
std::vector<const hldb::Any *> topStmts(const hldb::Any *body) {
  std::vector<const hldb::Any *> stmts;
  if (const hldb::Begin *const begin = any_cast<hldb::Begin>(body)) {
    if (begin->getStmts() != nullptr) {
      for (const hldb::Any *const stmt : *begin->getStmts()) stmts.emplace_back(stmt);
    }
  } else if (body != nullptr) {
    stmts.emplace_back(body);
  }
  return stmts;
}

hldb::AnyType typespecKind(const hldb::RefTypespec *ref) {
  if ((ref == nullptr) || (ref->getActual() == nullptr)) return hldb::AnyType::Any;
  return ref->getActual()->getAnyType();
}

// Checks that 'expr' is a reference named like 'var' that binds to 'var'.
void expectRefTo(const hldb::Any *expr, const hldb::Variable *var) {
  ASSERT_NE(expr, nullptr);
  const hldb::RefObj *const ref = any_cast<hldb::RefObj>(expr);
  ASSERT_NE(ref, nullptr) << "operand should be a reference to '" << var->getName() << "'";
  EXPECT_EQ(ref->getName(), var->getName());
  EXPECT_EQ(ref->getActual(), static_cast<const hldb::Any *>(var))
      << "reference '" << ref->getName() << "' should bind to the declared variable";
}

// The production 'name' of the randsequence among the statements of 'body'.
const hldb::Production *findProduction(const hldb::Any *body, std::string_view name) {
  if (const hldb::Function *const f = any_cast<hldb::Function>(body)) body = f->getStmt();
  for (const hldb::Any *const stmt : topStmts(body)) {
    if (const hldb::RandSequence *const seq = any_cast<hldb::RandSequence>(stmt)) {
      return hldb::findByName<hldb::Production>(name, seq->getProductions());
    }
  }
  return nullptr;
}

// The items of the only production list of 'production'.
std::vector<const hldb::Any *> productionItems(const hldb::Production *production) {
  std::vector<const hldb::Any *> items;
  if ((production == nullptr) || (production->getRsRules() == nullptr)) return items;
  if (production->getRsRules()->size() != 1u) return items;
  const hldb::RsRule *const rule = production->getRsRules()->front();
  if (rule->getRsProds() == nullptr) return items;
  for (const hldb::Any *const item : *rule->getRsProds()) items.emplace_back(item);
  return items;
}
}  // namespace

namespace hlc {
class ValuePassingBetweenProductions0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.17.7--value-passing-between-productions_0.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // A subroutine declared in the compilation unit ($unit) or in a package.
  const hldb::TaskFunc *findUnitSubroutine(std::string_view name) const {
    if (m_unit == nullptr) return nullptr;
    if (const hldb::TaskFunc *const tf = hldb::findByName<hldb::TaskFunc>(name, m_unit->getTaskFuncs())) return tf;
    if (m_design->getAllPackages() != nullptr) {
      for (const hldb::Package *const pkg : *m_design->getAllPackages()) {
        if (const hldb::TaskFunc *const tf = hldb::findByName<hldb::TaskFunc>(name, pkg->getTaskFuncs())) return tf;
      }
    }
    return nullptr;
  }
  const hldb::Function *getF() const { return any_cast<hldb::Function>(findUnitSubroutine("F")); }
};

// Check: legal file.
TEST_F(ValuePassingBetweenProductions0Test, CompilerReportsNoErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0) << "this randsequence is legal (IEEE 1800-2023 Sec 18.17.7)";
}

// Check: compilation-unit function 'F' -- int return, no arguments, locals x.
TEST_F(ValuePassingBetweenProductions0Test, FunctionFSignatureAndLocalVariables) {
  const hldb::Function *const f = getF();
  ASSERT_NE(f, nullptr) << "function 'F' declared at compilation-unit scope not found";
  EXPECT_FALSE(f->getMethod()) << "F is not a class method";
  EXPECT_EQ(typespecKind(f->getReturn()), hldb::AnyType::IntTypespec) << "F returns int";
  EXPECT_TRUE((f->getIODecls() == nullptr) || f->getIODecls()->empty()) << "F() takes no argument";
  ASSERT_NE(f->getVariables(), nullptr);
  ASSERT_EQ(f->getVariables()->size(), 2u)
      << "F's only variables are its locals: x, and implicit function variable";
  {
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>("x", f->getVariables());
    ASSERT_NE(var, nullptr) << "local 'x' not found";
    EXPECT_EQ(typespecKind(var->getTypespec()), hldb::AnyType::IntTypespec) << "x is 'int'";
  }
}

// Check: the function-local variables are not rand (37.17 details 15/22).
TEST_F(ValuePassingBetweenProductions0Test, LocalVariablesRandTypeIsNotRand) {
  const hldb::Function *const f = getF();
  ASSERT_NE(f, nullptr);
  for (std::string_view name : {"x"}) {
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>(name, f->getVariables());
    ASSERT_NE(var, nullptr) << "local '" << name << "' not found";
    EXPECT_EQ(var->getRandType(), vpiNotRand)
        << "IEEE 1800-2023 Sec 37.17 details 15/22: vpiRandType is one of vpiRand, vpiRandC or vpiNotRand; "
           "the plain local '"
        << name << "' is vpiNotRand";
  }
}

// Check: F's body is "randsequence ... ; return x;" -- two statements, in that order.
TEST_F(ValuePassingBetweenProductions0Test, FunctionFBodyIsRandsequenceThenReturn) {
  const hldb::Function *const f = getF();
  ASSERT_NE(f, nullptr);
  ASSERT_NE(f->getVariables(), nullptr);
  const hldb::Variable *const local = hldb::findByName<hldb::Variable>("x", f->getVariables());
  ASSERT_NE(local, nullptr);
  const std::vector<const hldb::Any *> stmts = topStmts(f->getStmt());
  ASSERT_EQ(stmts.size(), 2u) << "F's body has two statements: the randsequence and the return";
  ASSERT_NE(stmts[0], nullptr);
  // There is no VPI object for randsequence (Clause 37), so only check that it was kept as one statement
  // and that its code blocks were not flattened into F's body.
  EXPECT_NE(stmts[0]->getAnyType(), hldb::AnyType::ReturnStmt) << "the randsequence statement is kept";
  EXPECT_NE(stmts[0]->getAnyType(), hldb::AnyType::Assignment)
      << "the code-block assignments belong to their productions, not to F's body";
  const hldb::ReturnStmt *const ret = any_cast<hldb::ReturnStmt>(stmts[1]);
  ASSERT_NE(ret, nullptr) << "the last statement is 'return x;'";
  expectRefTo(ret->getCondition(), local);
}

// Check: production names are local to the randsequence (18.17) -- they are not declared in function F.
TEST_F(ValuePassingBetweenProductions0Test, ProductionNamesAreLocalToTheRandsequence) {
  const hldb::Function *const scope = getF();
  ASSERT_NE(scope, nullptr) << "function 'F' not found";
  for (std::string_view name : {"main", "first", "second", "third", "add", "y"}) {
    EXPECT_EQ(hldb::findByName<hldb::Variable>(name, scope->getVariables()), nullptr)
        << "production '" << name << "' must not become a variable of function F";
    EXPECT_EQ(findUnitSubroutine(name), nullptr) << "production '" << name << "' must not become a subroutine";
  }
}

// 18.17.7: "Data can be passed down to a production about to be generated"; "the syntax for passing data to the
// production is the same as a task call".
TEST_F(ValuePassingBetweenProductions0Test, ArgumentsArePassedToProductionAdd) {
  struct Expected {
    std::string_view production, argument;
  };
  for (const Expected &e : {Expected{"first", "10"}, Expected{"second", "5"}, Expected{"third", ""}}) {
    const std::vector<const hldb::Any *> items = productionItems(findProduction(getF(), e.production));
    ASSERT_EQ(items.size(), 1u) << e.production;
    const hldb::ProductionCall *const call = any_cast<hldb::ProductionCall>(items[0]);
    ASSERT_NE(call, nullptr) << e.production;
    EXPECT_EQ(call->getName(), "add") << e.production;
    if (e.argument.empty()) {
      EXPECT_TRUE((call->getArguments() == nullptr) || call->getArguments()->empty()) << "add() uses the default";
      continue;
    }
    ASSERT_NE(call->getArguments(), nullptr) << e.production;
    ASSERT_EQ(call->getArguments()->size(), 1u) << e.production;
    const hldb::Constant *const value = call->getArguments()->front()->getHighConn<hldb::Constant>();
    ASSERT_NE(value, nullptr) << e.production;
    EXPECT_EQ(value->getDecompile(), e.argument) << e.production;
  }
}

TEST_F(ValuePassingBetweenProductions0Test, ProductionAddDeclaresFormalYWithDefault) {
  const hldb::Production *const add = findProduction(getF(), "add");
  ASSERT_NE(add, nullptr);
  ASSERT_NE(add->getIODecls(), nullptr);
  ASSERT_EQ(add->getIODecls()->size(), 1u);
  const hldb::IODecl *const y = add->getIODecls()->front();
  EXPECT_EQ(y->getName(), "y");
  EXPECT_EQ(y->getDirection(), vpiInput) << "a formal without a direction is an input, as in a task prototype";
  EXPECT_EQ(typespecKind(y->getTypespec()), hldb::AnyType::IntTypespec) << "int y";
  const hldb::Constant *const value = y->getExpr<hldb::Constant>();
  ASSERT_NE(value, nullptr);
  EXPECT_EQ(value->getDecompile(), "2");
}

// 18.17.7: "arguments passed down to a production are available throughout the production."
TEST_F(ValuePassingBetweenProductions0Test, CodeBlockOfAddReadsFormalY) {
  const hldb::Production *const add = findProduction(getF(), "add");
  ASSERT_NE(add, nullptr);
  const std::vector<const hldb::Any *> items = productionItems(add);
  ASSERT_EQ(items.size(), 1u);
  const std::vector<const hldb::Any *> block = topStmts(any_cast<hldb::Begin>(items[0]));
  ASSERT_EQ(block.size(), 1u);
  const hldb::Assignment *const assign = any_cast<hldb::Assignment>(block[0]);
  ASSERT_NE(assign, nullptr) << "x = x + y";
  const hldb::Operation *const sum = assign->getRhs<hldb::Operation>();
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->getOpType(), vpiAddOp);
  ASSERT_NE(sum->getOperands(), nullptr);
  ASSERT_EQ(sum->getOperands()->size(), 2u);
  const hldb::Variable *const formal = hldb::findByName<hldb::Variable>("y", add->getVariables());
  ASSERT_NE(formal, nullptr);
  expectRefTo(sum->getOperands()->back(), formal);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
