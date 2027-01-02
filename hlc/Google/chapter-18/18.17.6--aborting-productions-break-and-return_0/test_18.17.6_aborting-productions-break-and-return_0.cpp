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
// SV source under test: tests/Google/chapter-18/18.17.6--aborting-productions-break-and-return_0.sv
// (IEEE 1800-2023 18.17 randsequence, 18.17.6 "Aborting productions--break and return")
//
//   /*
//   :name: aborting_productions_break_and_return_0
//   :description: break statement test
//   :tags: 18.17.6
//   */
//
//   function int F();
//       int x;
//       int break_on = 1;
//
//       randsequence( main )
//         main : first second third;
//         first : { x = x + 10; };
//         second : { if(break_on == 1) break; } fourth;
//         third : { x = x + 10; };
//         fourth : { x = x + 15; };
//       endsequence
//       return x;
//   endfunction
//
// ---------------------------------------------------------------------------
// WHAT WE HAVE TO CHECK (derived from the SV text + IEEE 1800-2023 only):
//   1. The randsequence is legal -> no fatal/syntax error (18.17.6: break may appear in any code block; 'second : {
//   if (break_on == 1) break; } fourth;' mixes a code block and a production item in one production list). The
//   one error is 'int break_on = 1;' in the static function F without a lifetime keyword (6.21).
//   2. Function 'F' at compilation-unit scope: not a class method, returns
//      int, no argument, and its variables are the locals 'int x', 'int break_on = 1'
//      and the implicit return variable 'F' (Sec 13.4.1).
//   3. The locals are not rand: vpiRandType == vpiNotRand (37.17 details
//      15/22: the value is one of vpiRand/vpiRandC/vpiNotRand).
//   4. F's body is exactly two statements in order: the randsequence
//      statement, then 'return x;' bound to the local x. The production code
//      blocks must NOT appear as plain statements of F.
//   5. 18.17: "All production identifiers are local to the scope" of the
//      randsequence -- main, first, second, third, fourth are not variables of F and not
//      compilation-unit subroutines.
//   6. 18.17.6: break "can appear in any code block". It is the statement of
//      the if in the code block of 'second', before the item 'fourth'.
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
//   - Run time: first adds 10, then the break in second "forces a jump out of
//     the randsequence block" (break_on == 1), so fourth and third are never
//     generated and F returns 10; F is never called here (see _1).
// ---------------------------------------------------------------------------

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/break_stmt.h>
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
class AbortingProductionsBreakAndReturn0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.17.6--aborting-productions-break-and-return_0.hlc"}); }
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

// Check: the randsequence is legal (18.17.6), but 'F' is a compilation-unit function, so it and its locals are
// static by default (6.21), and "int break_on = 1;" needs an explicit static keyword because it has an
// initialization value. It has neither "static" nor "automatic", so it is an error as written.
TEST_F(AbortingProductionsBreakAndReturn0Test, LocalBreakOnInitializerWithoutLifetimeIsReported) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0) << "this randsequence is legal (IEEE 1800-2023 Sec 18.17.6)";
  EXPECT_NE(findEvent(EventType::MissingLifetimeKeyword, "break_on", 18, 9), nullptr);
}

// Check: compilation-unit function 'F' -- int return, no arguments, locals x, break_on.
TEST_F(AbortingProductionsBreakAndReturn0Test, FunctionFSignatureAndLocalVariables) {
  const hldb::Function *const f = getF();
  ASSERT_NE(f, nullptr) << "function 'F' declared at compilation-unit scope not found";
  EXPECT_FALSE(f->getMethod()) << "F is not a class method";
  EXPECT_EQ(typespecKind(f->getReturn()), hldb::AnyType::IntTypespec) << "F returns int";
  EXPECT_TRUE((f->getIODecls() == nullptr) || f->getIODecls()->empty()) << "F() takes no argument";
  ASSERT_NE(f->getVariables(), nullptr);
  ASSERT_EQ(f->getVariables()->size(), 3u)
      << "F's only variables are its locals: x, break_on, and implicit function variable";
  {
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>("x", f->getVariables());
    ASSERT_NE(var, nullptr) << "local 'x' not found";
    EXPECT_EQ(typespecKind(var->getTypespec()), hldb::AnyType::IntTypespec) << "x is 'int'";
  }
  {
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>("break_on", f->getVariables());
    ASSERT_NE(var, nullptr) << "local 'break_on' not found";
    EXPECT_EQ(typespecKind(var->getTypespec()), hldb::AnyType::IntTypespec) << "break_on is 'int'";
    const hldb::Constant *const value = var->getExpr<hldb::Constant>();
    ASSERT_NE(value, nullptr) << "break_on is initialized to the literal 1";
    EXPECT_EQ(value->getDecompile(), "1");
  }
}

// Check: the function-local variables are not rand (37.17 details 15/22).
TEST_F(AbortingProductionsBreakAndReturn0Test, LocalVariablesRandTypeIsNotRand) {
  const hldb::Function *const f = getF();
  ASSERT_NE(f, nullptr);
  for (std::string_view name : {"x", "break_on"}) {
    const hldb::Variable *const var = hldb::findByName<hldb::Variable>(name, f->getVariables());
    ASSERT_NE(var, nullptr) << "local '" << name << "' not found";
    EXPECT_EQ(var->getRandType(), vpiNotRand)
        << "IEEE 1800-2023 Sec 37.17 details 15/22: vpiRandType is one of vpiRand, vpiRandC or vpiNotRand; "
           "the plain local '"
        << name << "' is vpiNotRand";
  }
}

// Check: F's body is "randsequence ... ; return x;" -- two statements, in that order.
TEST_F(AbortingProductionsBreakAndReturn0Test, FunctionFBodyIsRandsequenceThenReturn) {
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
TEST_F(AbortingProductionsBreakAndReturn0Test, ProductionNamesAreLocalToTheRandsequence) {
  const hldb::Function *const scope = getF();
  ASSERT_NE(scope, nullptr) << "function 'F' not found";
  for (std::string_view name : {"main", "first", "second", "third", "fourth"}) {
    EXPECT_EQ(hldb::findByName<hldb::Variable>(name, scope->getVariables()), nullptr)
        << "production '" << name << "' must not become a variable of function F";
    EXPECT_EQ(findUnitSubroutine(name), nullptr) << "production '" << name << "' must not become a subroutine";
  }
}

// 18.17.6: "Two procedural statements can be used to terminate a production prematurely: break and return.
// These two statements can appear in any code block"
TEST_F(AbortingProductionsBreakAndReturn0Test, BreakInCodeBlockOfProductionSecond) {
  const std::vector<const hldb::Any *> items = productionItems(findProduction(getF(), "second"));
  ASSERT_EQ(items.size(), 2u) << "second : { if(break_on == 1) break; } fourth;";

  const std::vector<const hldb::Any *> block = topStmts(any_cast<hldb::Begin>(items[0]));
  ASSERT_EQ(block.size(), 1u);
  const hldb::IfStmt *const ifStmt = any_cast<hldb::IfStmt>(block[0]);
  ASSERT_NE(ifStmt, nullptr);
  const hldb::Operation *const condition = ifStmt->getCondition<hldb::Operation>();
  ASSERT_NE(condition, nullptr);
  EXPECT_EQ(condition->getOpType(), vpiEqOp);
  EXPECT_NE(ifStmt->getStmt<hldb::BreakStmt>(), nullptr) << "the if statement holds the break";

  const hldb::ProductionCall *const next = any_cast<hldb::ProductionCall>(items[1]);
  ASSERT_NE(next, nullptr) << "the item that the break skips";
  EXPECT_EQ(next->getName(), "fourth");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
