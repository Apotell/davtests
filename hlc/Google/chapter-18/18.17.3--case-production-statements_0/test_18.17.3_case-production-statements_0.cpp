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
// SV source under test: tests/Google/chapter-18/18.17.3--case-production-statements_0.sv
// (IEEE 1800-2023 18.17 randsequence, 18.17.3 "Case production statements", 23.9 scope rules)
//
//   /*
//   :name: case_production_statements_0
//   :description: randcase case statement test
//   :tags: 18.17.3
//   */
//
//   function int F();
//       int x;
//       randsequence( main )
//         main : case (switch)
//             0 : zero;
//             1 : first;
//             2 : second;
//             default : third;
//         endcase;
//         zero2 : { x = 0; };
//         first : { x = 10; };
//         second : { x = 2; };
//         third : { x = 3; };
//       endsequence
//
//       return x;
//   endfunction
//
//   // 18.17.3, ILLEGAL: two default items in one case production statement
//   function automatic void TwoDefaults(int n);
//       randsequence( main )
//         main : case (n)
//             0 : low;
//             default : high;
//             default : low;
//         endcase;
//         low : { n = 1; };
//         high : { n = 2; };
//       endsequence
//   endfunction
//
// ---------------------------------------------------------------------------
// WHAT WE HAVE TO CHECK (derived from the SV text + IEEE 1800-2023 only):
//   1. The file is ILLEGAL (even though it has no :should_fail_because:
//      tag), for three independent reasons:
//        a) 'switch' is NOT a SystemVerilog keyword (absent from Table B.1)
//           and is not declared anywhere -- not in F, not at
//           compilation-unit scope. IEEE 1800-2023 Sec 23.9: an identifier
//           referenced in a function "shall be declared either ... locally or
//           within" an enclosing scope.
//        b) The case production selects 'zero', but no production named
//           'zero' exists (only 'zero2' is defined). An rs_production_item
//           names a production of the randsequence (Syntax 18-13/18-16).
//        c) TwoDefaults has two default items in one case production (item 6).
//      - coarse check: at least one fatal/syntax/error diagnostic exists.
//      - specific check: an undefined-variable diagnostic
//        (UndefinedVariable) names 'switch'.
//      - specific check: an undefined-production diagnostic
//        (UndefinedProduction) names 'zero' at 20:15.
//   2. Apart from that, the model is still built as written: function 'F' at
//      compilation-unit scope, not a class method, returns int, no argument,
//      and its variables are the local 'int x' and the implicit return
//      variable 'F' (Sec 13.4.1); 'switch' must NOT be invented as a
//      local variable.
//   3. The local x is not rand: vpiRandType == vpiNotRand (37.17).
//   4. F's body is exactly two statements: the randsequence statement, then
//      'return x;' bound to x. The production code blocks must NOT appear as
//      plain statements of F.
//   5. 18.17: production identifiers (main, zero2, first, second, third) are
//      local to the randsequence -- not variables of F, not subroutines.
//   6. 18.17.3: "Multiple default statements in one case production
//      statement shall be illegal." The second default of TwoDefaults is an
//      error; the single default of F is not.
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
//   - The exact error wording/location: not defined by the standard.
// ---------------------------------------------------------------------------

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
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
class CaseProductionStatements0Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "18.17.3--case-production-statements_0.hlc"}); }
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

// Check: undeclared 'switch' and undefined production 'zero' make the file illegal.
TEST_F(CaseProductionStatements0Test, CompilerRejectsUndeclaredSwitchAndUndefinedProductionZero) {
  // NOTE: the case production of F itself is legal (Syntax 18-16); only 'switch' and 'zero' make F
  // illegal. The rule-specific check is UnresolvedIdentifierDiagnosticNamesSwitch below.
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_GT(stats.m_fatals + stats.m_syntaxes + stats.m_errors, 0)
      << "'switch' is not a keyword (Table B.1) and is never declared (IEEE 1800-2023 Sec 23.9), and "
         "production 'zero' is used but only 'zero2' is defined (Sec 18.17)";
}

// Check: the diagnostic is about the identifier 'switch'.
TEST_F(CaseProductionStatements0Test, UnresolvedIdentifierDiagnosticNamesSwitch) {
  EXPECT_NE(findEvent(EventType::UndefinedVariable, "switch"), nullptr)
      << "expected an undefined-variable diagnostic for 'switch' (IEEE 1800-2023 Sec 23.9)";
}

// Check: compilation-unit function 'F' -- int return, no arguments, local int 'x'.
TEST_F(CaseProductionStatements0Test, FunctionFSignatureAndLocalVariable) {
  const hldb::Function *const f = getF();
  ASSERT_NE(f, nullptr) << "function 'F' declared at compilation-unit scope not found";
  EXPECT_FALSE(f->getMethod()) << "F is not a class method";
  EXPECT_EQ(typespecKind(f->getReturn()), hldb::AnyType::IntTypespec) << "F returns int";
  EXPECT_TRUE((f->getIODecls() == nullptr) || f->getIODecls()->empty()) << "F() takes no argument";
  ASSERT_NE(f->getVariables(), nullptr);
  ASSERT_EQ(f->getVariables()->size(), 2u)
      << "F's only variable is the local 'x' (F has no argument), and implicit function variable";
  const hldb::Variable *const local = hldb::findByName<hldb::Variable>("x", f->getVariables());
  ASSERT_NE(local, nullptr) << "local 'x' not found";
  EXPECT_EQ(typespecKind(local->getTypespec()), hldb::AnyType::IntTypespec) << "x is 'int'";
}

// Check: the function-local variable is not rand (37.17 details 15/22).
TEST_F(CaseProductionStatements0Test, LocalVariableRandTypeIsNotRand) {
  const hldb::Function *const f = getF();
  ASSERT_NE(f, nullptr);
  const hldb::Variable *const local = hldb::findByName<hldb::Variable>("x", f->getVariables());
  ASSERT_NE(local, nullptr) << "local variable 'x' not found";
  EXPECT_EQ(local->getRandType(), vpiNotRand)
      << "IEEE 1800-2023 Sec 37.17 details 15/22: vpiRandType is one of vpiRand, vpiRandC or vpiNotRand; "
         "a plain local 'x' is vpiNotRand";
}

// Check: F's body is "randsequence ... ; return x;" -- two statements, in that order.
TEST_F(CaseProductionStatements0Test, FunctionFBodyIsRandsequenceThenReturn) {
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
TEST_F(CaseProductionStatements0Test, ProductionNamesAreLocalToTheRandsequence) {
  const hldb::Function *const scope = getF();
  ASSERT_NE(scope, nullptr) << "function 'F' not found";
  for (std::string_view name : {"main", "zero2", "first", "second", "third"}) {
    EXPECT_EQ(hldb::findByName<hldb::Variable>(name, scope->getVariables()), nullptr)
        << "production '" << name << "' must not become a variable of function F";
    EXPECT_EQ(findUnitSubroutine(name), nullptr) << "production '" << name << "' must not become a subroutine";
  }
}

TEST_F(CaseProductionStatements0Test, CaseItemNamingAnUndefinedProductionIsReported) {
  // IEEE 1800-2023 18.17 (Syntax 18-13, p.566): rs_production_item ::= rs_production_identifier; all
  // production identifiers are local to the randsequence (p.567). The case item `0 : zero;` names
  // 'zero', but only zero2, first, second and third are defined, so 'zero' is an undefined production.
  // An error by inference from the grammar and the local scope; there is no explicit "shall be an
  // error" sentence.
  ASSERT_NE(findEvent(EventType::UndefinedProduction, "zero", 20, 15), nullptr)
      << "the case item `0 : zero;` names a production that the randsequence does not define";
}

// 18.17.3: "Multiple default statements in one case production statement shall be illegal."
TEST_F(CaseProductionStatements0Test, SecondDefaultIsReported) {
  EXPECT_FALSE(findEvents(EventType::DuplicateDeclaration, 40).empty()) << "the second default of TwoDefaults";
}

// The legal form: F has one default item, after three items with an expression.
TEST_F(CaseProductionStatements0Test, SingleDefaultOfFSelectsThird) {
  const std::vector<const hldb::Any *> items = productionItems(findProduction(getF(), "main"));
  ASSERT_EQ(items.size(), 1u);
  const hldb::CaseStmt *const caseStmt = any_cast<hldb::CaseStmt>(items[0]);
  ASSERT_NE(caseStmt, nullptr);
  ASSERT_NE(caseStmt->getCaseItems(), nullptr);
  ASSERT_EQ(caseStmt->getCaseItems()->size(), 4u);
  for (size_t i = 0; i < 3u; ++i) {
    const hldb::CaseItem *const item = caseStmt->getCaseItems()->at(i);
    ASSERT_NE(item->getExprs(), nullptr) << "item " << i;
    EXPECT_EQ(item->getExprs()->size(), 1u) << "item " << i;
  }
  const hldb::CaseItem *const last = caseStmt->getCaseItems()->at(3);
  EXPECT_TRUE((last->getExprs() == nullptr) || last->getExprs()->empty()) << "default has no expression";
  const hldb::ProductionCall *const call = last->getStmt<hldb::ProductionCall>();
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), "third");
  EXPECT_TRUE(findEvents(EventType::DuplicateDeclaration, 23).empty()) << "a single default is legal";
}

TEST_F(CaseProductionStatements0Test, CaseItemsOfTwoDefaults) {
  EXPECT_EQ(m_session->getEventListener()->getStats().m_syntaxes, 0) << "the second default is not a syntax error";
  const hldb::Any *const f = findUnitSubroutine("TwoDefaults");
  ASSERT_NE(f, nullptr);
  const std::vector<const hldb::Any *> items = productionItems(findProduction(f, "main"));
  ASSERT_EQ(items.size(), 1u);
  const hldb::CaseStmt *const caseStmt = any_cast<hldb::CaseStmt>(items[0]);
  ASSERT_NE(caseStmt, nullptr);
  ASSERT_NE(caseStmt->getCaseItems(), nullptr);
  ASSERT_EQ(caseStmt->getCaseItems()->size(), 3u);
  const std::vector<std::string_view> names = {"low", "high", "low"};
  for (size_t i = 0; i < names.size(); ++i) {
    const hldb::CaseItem *const item = caseStmt->getCaseItems()->at(i);
    EXPECT_EQ((item->getExprs() == nullptr) || item->getExprs()->empty(), i > 0) << "0, default, default: item " << i;
    const hldb::ProductionCall *const call = item->getStmt<hldb::ProductionCall>();
    ASSERT_NE(call, nullptr) << "item " << i;
    EXPECT_EQ(call->getName(), names[i]) << "item " << i;
  }
  for (std::string_view name : {"low", "high"}) {
    const std::vector<const hldb::Any *> blocks = productionItems(findProduction(f, name));
    ASSERT_EQ(blocks.size(), 1u) << name;
    EXPECT_EQ(topStmts(any_cast<hldb::Begin>(blocks[0])).size(), 1u) << name << " is one code block";
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
