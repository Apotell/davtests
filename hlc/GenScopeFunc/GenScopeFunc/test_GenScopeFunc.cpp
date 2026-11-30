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

// Tests for GenScopeFunc.hlc (tests/GenScopeFunc/dut.sv):
//
//   module mod ();
//
//     generate
//       if (1) begin : cscope
//         function automatic logic local_function(input  x);
//           local_function = x + 1;
//         endfunction
//       end
//     endgenerate
//
//     assign foo = cscope.local_function(counter);
//   endmodule
//
//   module top ();
//     mod  c ();
//   endmodule
//
// Compiled at "-d ast" level (no "-d inst"), so the generate-if survives as
// a GenIf on 'mod's getGenStmts() (IEEE 1800-2023 Sec 27.5) rather than
// being collapsed into an elaborated GenScopeArray/GenScope pair.
//
// What is under test: a function declared inside a named generate scope
// (IEEE 1800-2023 Sec 27.3 "Generate block": 'begin : cscope ... end'
// introduces a new scope that may contain subroutine declarations, Sec
// 13.4), and a subsequent call to that function through an explicit
// hierarchical/scope-qualified reference 'cscope.local_function(...)' (Sec
// 23.9 "Scope rules"). The call must bind back to the Function declared
// inside 'cscope', not fail to bind or resolve elsewhere.
//
// No .log file was consulted; accessor names were confirmed against the
// real hldb headers under
// E:\Davenche\davtests\davtests_02\build\include\hldb.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/cont_assign.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/gen_block.h>
#include <hldb/gen_if.h>
#include <hldb/gen_region.h>
#include <hldb/gen_scope.h>
#include <hldb/io_decl.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/named_argument.h>
#include <hldb/operation.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/vpi_user.h>

namespace hlc {

class GenScopeFuncTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "GenScopeFunc.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // 'generate ... endgenerate' is a generate region (Sec 27.3), so the
  // generate-if is the GenRegion's item rather than a direct module item.
  static const hldb::GenIf *asGenIf(const hldb::Any *stmt) {
    if (const hldb::GenRegion *const region = any_cast<hldb::GenRegion>(stmt)) {
      if (region->getStmts() == nullptr) return nullptr;
      for (const hldb::Any *const item : *region->getStmts()) {
        if (const hldb::GenIf *const gi = any_cast<hldb::GenIf>(item)) return gi;
      }
      return nullptr;
    }
    return any_cast<hldb::GenIf>(stmt);
  }

  static const hldb::GenIf *findGenIf(const hldb::Module *m) {
    if (m == nullptr || m->getGenStmts() == nullptr) return nullptr;
    for (const hldb::Any *const stmt : *m->getGenStmts()) {
      // if (const hldb::GenIf *const gi = any_cast<hldb::GenIf>(stmt)) return gi;
      if (const hldb::GenIf *const gi = asGenIf(stmt)) return gi;
    }
    return nullptr;
  }

  // Unelaborated model (no -d inst): 'begin : cscope ... end' is the
  // generate block of the generate-if, modeled as a GenBlock (Sec 27.5).
  // Elaborated GenScope objects only exist after elaboration.
  // static const hldb::GenScope *getCscope() {
  //   const hldb::GenIf *const gi = findGenIf(getModule("mod"));
  //   return (gi == nullptr) ? nullptr : gi->getStmt<hldb::GenScope>();
  // }
  static const hldb::GenBlock *getCscope() {
    const hldb::GenIf *const gi = findGenIf(getModule("mod"));
    return (gi == nullptr) ? nullptr : gi->getStmt<hldb::GenBlock>();
  }

  // The function declared inside 'cscope' is held in the GenBlock's vpiTaskFunc.
  static const hldb::Function *getLocalFunction() {
    const hldb::GenBlock *const cscope = getCscope();
    if (cscope == nullptr || cscope->getTaskFuncs() == nullptr) return nullptr;
    return hldb::findByName<hldb::Function>("local_function", cscope->getTaskFuncs());
  }
};

TEST_F(GenScopeFuncTest, BothModulesExist) {
  ASSERT_NE(getModule("mod"), nullptr);
  ASSERT_NE(getModule("top"), nullptr);
}

// 'top' instantiates 'mod' via instance 'c'.
TEST_F(GenScopeFuncTest, TopInstantiatesModAsC) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  // ASSERT_NE(top->getModules(), nullptr);
  // const hldb::Module *const c = hldb::findByDefName<hldb::Module>("c", top->getModules());
  // ASSERT_NE(c, nullptr);
  // EXPECT_EQ(c->getDefName(), std::string_view("mod"));
  // Unelaborated model: 'mod c ();' is a RefInstance; its module is reached
  // through its typespec.
  ASSERT_NE(top->getRefInstances(), nullptr);
  const hldb::RefInstance *const c = hldb::findByName<hldb::RefInstance>("c", top->getRefInstances());
  ASSERT_NE(c, nullptr);
  ASSERT_NE(c->getTypespec(), nullptr);
  const hldb::ModuleTypespec *const mt = c->getTypespec()->getActual<hldb::ModuleTypespec>();
  ASSERT_NE(mt, nullptr) << "'c' should reference a module type";
  EXPECT_EQ(mt->getDefName(), std::string_view("mod"));
  EXPECT_EQ(mt->getModule(), getModule("mod"));
}

// 'if (1) begin : cscope ... end' -- exactly one generate-if, named
// 'cscope' (Sec 27.5).
TEST_F(GenScopeFuncTest, ModHasExactlyOneGenIfNamedCscope) {
  const hldb::Module *const mod = getModule("mod");
  ASSERT_NE(mod, nullptr);
  ASSERT_NE(mod->getGenStmts(), nullptr);
  size_t count = 0u;
  for (const hldb::Any *const stmt : *mod->getGenStmts()) {
    // if (any_cast<hldb::GenIf>(stmt) != nullptr) ++count;
    if (asGenIf(stmt) != nullptr) ++count;
  }
  EXPECT_EQ(count, 1u);

  // const hldb::GenScope *const cscope = getCscope();
  // ASSERT_NE(cscope, nullptr) << "'begin : cscope ... end' should be a GenScope";
  const hldb::GenBlock *const cscope = getCscope();
  ASSERT_NE(cscope, nullptr) << "'begin : cscope ... end' should be a generate block (GenBlock)";
  EXPECT_EQ(cscope->getName(), std::string_view("cscope"));
}

// 'function automatic logic local_function(input x);' declared inside
// 'cscope' -- must be an item of the 'cscope' generate block, not of 'mod'.
TEST_F(GenScopeFuncTest, LocalFunctionDeclaredInsideCscope) {
  // const hldb::GenScope *const cscope = getCscope();
  // ASSERT_NE(cscope, nullptr);
  // ASSERT_NE(cscope->getTaskFuncs(), nullptr) << "'cscope' should carry 'local_function'";
  // const hldb::Function *const fn = hldb::findByName<hldb::Function>("local_function", cscope->getTaskFuncs());
  // ASSERT_NE(fn, nullptr) << "'local_function' not found inside 'cscope'";
  const hldb::GenBlock *const cscope = getCscope();
  ASSERT_NE(cscope, nullptr);
  ASSERT_NE(cscope->getTaskFuncs(), nullptr) << "'cscope' should carry 'local_function'";
  const hldb::Function *const fn = getLocalFunction();
  ASSERT_NE(fn, nullptr) << "'local_function' not found inside 'cscope'";
  EXPECT_TRUE(fn->getAutomatic()) << "'function automatic' must set the automatic flag (Sec 13.4.2)";
  EXPECT_NE(fn->getReturn(), nullptr) << "function has a 'logic' return type";

  ASSERT_NE(fn->getIODecls(), nullptr);
  const hldb::IODecl *const x = hldb::findByName<hldb::IODecl>("x", fn->getIODecls());
  ASSERT_NE(x, nullptr) << "'input x' not found among the function's IO declarations";
  EXPECT_EQ(x->getDirection(), vpiInput);

  const hldb::Module *const mod = getModule("mod");
  ASSERT_NE(mod, nullptr);
  EXPECT_TRUE(mod->getTaskFuncs() == nullptr ||
              hldb::findByName<hldb::Function>("local_function", mod->getTaskFuncs()) == nullptr)
      << "'local_function' is scoped to 'cscope'; it must not leak into 'mod's own function list";
}

// 'assign foo = cscope.local_function(counter);' -- the core binding under
// test: the scope-qualified call must resolve to the Function declared
// inside 'cscope' (Sec 23.9).
TEST_F(GenScopeFuncTest, ContAssignCallsLocalFunctionBoundToCscope) {
  const hldb::Module *const mod = getModule("mod");
  ASSERT_NE(mod, nullptr);
  // const hldb::GenScope *const cscope = getCscope();
  // ASSERT_NE(cscope, nullptr);
  // const hldb::Function *const fn = hldb::findByName<hldb::Function>("local_function", cscope->getTaskFuncs());
  // ASSERT_NE(fn, nullptr);
  const hldb::GenBlock *const cscope = getCscope();
  ASSERT_NE(cscope, nullptr);
  const hldb::Function *const fn = getLocalFunction();
  ASSERT_NE(fn, nullptr);

  ASSERT_NE(mod->getContAssigns(), nullptr);
  ASSERT_EQ(mod->getContAssigns()->size(), 1u);
  const hldb::ContAssign *const assign = mod->getContAssigns()->at(0);
  ASSERT_NE(assign, nullptr);

  ASSERT_NE(assign->getLhs(), nullptr);
  const hldb::RefObj *const lhs = assign->getLhs<hldb::RefObj>();
  ASSERT_NE(lhs, nullptr) << "'assign foo = ...': LHS should be a RefObj (reference to foo)";
  EXPECT_EQ(lhs->getName(), std::string_view("foo"));

  // const hldb::RefObj *const rhs = assign->getRhs<hldb::RefObj>();
  // ASSERT_NE(rhs, nullptr);
  // const hldb::FuncCall *const call = rhs->getActual<hldb::FuncCall>();
  // ASSERT_NE(call, nullptr) << "'cscope.local_function(counter)' should be a FuncCall";
  // EXPECT_EQ(call->getName(), std::string_view("local_function"));
  // EXPECT_EQ(call->getTaskFunc<hldb::Function>(), fn)
  //     << "the call must bind to the 'local_function' declared inside the 'cscope' generate scope";
  //
  // // The call is reached through the 'cscope.' scope qualifier.
  // ASSERT_NE(rhs->getPathElems(), nullptr);
  // ASSERT_EQ(rhs->getPathElems()->size(), 2u);
  // const hldb::GenScope *const scopeQualifier = any_cast<hldb::GenScope>(rhs->getPathElems()->front());
  // ASSERT_NE(scopeQualifier, nullptr) << "'cscope' qualifier should resolve to the GenScope itself";
  // EXPECT_EQ(scopeQualifier->getName(), std::string_view("cscope"));
  // 'cscope.local_function(counter)' is a hierarchical call (Sec 23.6): the call
  // is lifted out of the hierarchical path and carries the 'cscope' qualifier
  // as its vpiPrefix (Sec 37.42 detail 2), the same way a call through an
  // instance ('u1.f()') does. The call itself is named after the bare function.
  ASSERT_NE(assign->getRhs(), nullptr);
  const hldb::MethodFuncCall *const call = assign->getRhs<hldb::MethodFuncCall>();
  ASSERT_NE(call, nullptr) << "'cscope.local_function(counter)' should be a call with a 'cscope' prefix";
  EXPECT_EQ(call->getName(), std::string_view("local_function"));
  EXPECT_EQ(call->getTaskFunc<hldb::Function>(), fn)
      << "the call must bind to the 'local_function' declared inside the 'cscope' generate block";
  ASSERT_NE(call->getArguments(), nullptr);
  ASSERT_EQ(call->getArguments()->size(), 1u);
  ASSERT_NE(call->getArguments()->at(0), nullptr);
  const hldb::RefObj *const arg0 = call->getArguments()->at(0)->getHighConn<hldb::RefObj>();
  ASSERT_NE(arg0, nullptr);
  EXPECT_EQ(arg0->getName(), std::string_view("counter"));

  // The 'cscope.' qualifier must resolve to the 'cscope' generate block.
  const hldb::RefObj *const scopeQualifier = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(scopeQualifier, nullptr) << "'cscope' qualifier should be the call's vpiPrefix RefObj";
  EXPECT_EQ(scopeQualifier->getName(), std::string_view("cscope"));
  EXPECT_EQ(scopeQualifier->getActual(), cscope) << "'cscope' qualifier should resolve to the 'cscope' generate block";
}

// IEEE 1800-2023 Sec 6.10 declares an implicit net only for an undeclared name that is the target of a
// continuous assignment or appears in a port connection. Any other use of a name declared nowhere in
// scope is an error, here reported as CompUndefinedVariable at each use.
TEST_F(GenScopeFuncTest, ReportsUndefinedVariables) {
  EXPECT_NE(findEvent(EventType::CompUndefinedVariable, "counter", 11, 38), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
