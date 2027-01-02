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

// Spec-based validation of IEEE 1800-2023 sec. 16.2 simple immediate assertion.
//
// All expected values are derived from sec. 16.2 of the spec and the SV source.
// No expected value is taken from the HLDB log. Failing tests document
// HLC bugs.
//
// -- sec. 16.2 rules under test ----
//
// sec. 16.2 defines three forms of immediate assertion:
//   simple:   assert (expr) [pass_stmt] [else fail_stmt]
//   deferred: assert #0 (expr) ...       -> isDeferred = true
//   final:    assert final (expr) ...    -> isFinal    = true
//
// Rule 1 -- 'assert (expr)' without '#0' or 'final' is a SIMPLE immediate
//   assertion: it evaluates in the active simulation region.
//   -> ImmediateAssert::isDeferred must be false.
//   -> ImmediateAssert::isFinal   must be false.
//
// Rule 2 -- The expression is evaluated as a boolean (false = 0/X/Z -> fail).
//   'a != 0' is a binary inequality (sec. 11.4.5: vpiNeqOp).
//
// Rule 3 -- Action blocks are optional single statements; no begin...end needed.
//   The SV source provides both:
//     pass block: $display("pass")
//     fail block: $display("fail")
//   -> getStmt()     must be non-null (SysTaskCall for $display)
//   -> getElseStmt() must be non-null (SysTaskCall for $display)
//
// Rule 4 -- 'initial assert (expr)' is a single statement. No begin...end
//   wrapper. ImmediateAssert is the direct stmt of the Initial process.
//
// -- SV source ----
//   logic a = 1;
//   initial assert (a != 0) $display("pass") else $display("fail");
//
// -- Spec-correct HLDB ----
//   Net 'a': LogicTypespec, inline value = 1
//   Initial:
//     stmt = ImmediateAssert {
//       isDeferred = false,            // Rule 1
//       isFinal    = false,            // Rule 1
//       expr = Operation {             // Rule 2 -- 'a != 0'
//         opType:      vpiNeqOp
//         operands[0]: RefObj -> 'a'
//         operands[1]: Constant -> "0"
//       },
//       stmt = SysTaskCall {           // Rule 3 -- pass block
//         name: "$display"
//         arguments[0]: Constant {
//           value:     "pass"
//           size:      32   // sec. 5.9: 4 chars x 8 bits
//           constType: vpiStringConst
//         }
//       },
//       elseStmt = SysTaskCall {       // Rule 3 -- fail block
//         name: "$display"
//         arguments[0]: Constant {
//           value:     "fail"
//           size:      32   // sec. 5.9: 4 chars x 8 bits
//           constType: vpiStringConst
//         }
//       }
//     }

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/constant.h>
#include <hldb/design.h>
#include <hldb/immediate_assert.h>
#include <hldb/initial.h>
#include <hldb/logic_typespec.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/process_stmt.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/sys_func_call.h>
#include <hldb/variable.h>

#include <hldb/sv_vpi_user.h>
#include <hldb/vpi_hldb.h>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hlc {

class ImmediateAssertTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "16.2--assert.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

static const hldb::Module *getTop(const hldb::Design *d) {
  return hldb::findByDefName<hldb::Module>("top", d->getAllModules());
}

static const hldb::Variable *getVariableA(const hldb::Design *d) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getVariables()) return nullptr;
  return hldb::findByName<hldb::Variable>("a", m->getVariables());
}

static const hldb::ImmediateAssert *getAssert(const hldb::Design *d) {
  const hldb::Module *m = getTop(d);
  if (!m || !m->getProcesses() || m->getProcesses()->empty()) return nullptr;
  const auto *initial = any_cast<const hldb::Initial *>((*m->getProcesses())[0]);
  if (!initial) return nullptr;
  // sec. 16.2 Rule 4: assert is the direct statement of Initial -- no Begin.
  return initial->getStmt<hldb::ImmediateAssert>();
}

static const hldb::TFCall *getPassCall(const hldb::Design *d) {
  const auto *ia = getAssert(d);
  if (!ia) return nullptr;
  return ia->getStmt<hldb::TFCall>();
}

static const hldb::TFCall *getFailCall(const hldb::Design *d) {
  const auto *ia = getAssert(d);
  if (!ia) return nullptr;
  return ia->getElseStmt<hldb::TFCall>();
}

static const hldb::Constant *getFirstArg(const hldb::TFCall *call) {
  if (!call || !call->getArguments() || call->getArguments()->empty()) return nullptr;
  const hldb::NamedArgument *const arg0 = call->getArguments()->at(0);
  return arg0->getHighConn<hldb::Constant>();
}

// ----
// Module and net
// ----
TEST_F(ImmediateAssertTest, ModuleExists) { ASSERT_NE(getTop(m_design), nullptr) << "module 'top' not found"; }

TEST_F(ImmediateAssertTest, VariableA_HasLogicTypespec) {
  // SV source: 'logic a' -- sec. 6.3 declares a 4-state single-bit type.
  // 'logic a' has no net-type keyword (wire/tri/etc.), is not 'interconnect',
  // and is not a user-defined nettype, so per sec. 6.7/6.8 it must be a
  // Variable, not a Net, regardless of the module's default nettype.
  // HLDB must represent it as LogicTypespec.
  const hldb::Variable *const var = getVariableA(m_design);
  ASSERT_NE(var, nullptr) << "variable 'a' not found";
  ASSERT_NE(var->getTypespec(), nullptr) << "variable 'a' has no typespec";
  EXPECT_NE(var->getTypespec()->getActual<hldb::LogicTypespec>(), nullptr) << "'logic a' must produce a LogicTypespec";
}

TEST_F(ImmediateAssertTest, VariableA_InlineValue_Is1) {
  // SV source: 'logic a = 1' -- inline initializer literal 1.
  const hldb::Variable *const var = getVariableA(m_design);
  ASSERT_NE(var, nullptr);
  const auto *c = var->getExpr<hldb::Constant>();
  ASSERT_NE(c, nullptr) << "variable 'a' has no inline initializer value";
  EXPECT_EQ(std::string(c->getValue()), "1") << "'logic a = 1' -- inline initializer must be 1";
}

TEST_F(ImmediateAssertTest, VariableA_NotAlsoInNets) {
  // sec. 6.7/6.8: 'logic a' with no net-type keyword is a variable, never a
  // net -- it must not also appear in the module's net collection.
  const hldb::Module *const m = getTop(m_design);
  ASSERT_NE(m, nullptr);
  if (m->getNets() != nullptr) {
    EXPECT_EQ(hldb::findByName<hldb::Net>("a", m->getNets()), nullptr)
        << "'a' is a variable (no net-type keyword) and must not also appear in getNets()";
  }
}

// ----
// sec. 16.2 Rule 4: ImmediateAssert is the direct statement of the Initial
// process. 'initial assert (expr)' does not need begin...end.
// ----
TEST_F(ImmediateAssertTest, InitialHasDirectImmediateAssert) {
  ASSERT_NE(getAssert(m_design), nullptr) << "sec. 16.2 Rule 4: 'initial assert (...)' must produce an ImmediateAssert "
                                             "as the direct statement of the Initial -- no Begin wrapper needed "
                                             "for a single immediate assert statement";
}

// ----
// sec. 16.2 Rule 1: simple immediate assertion -- not deferred, not final.
// ----
TEST_F(ImmediateAssertTest, Assert_IsNotDeferred) {
  // sec. 16.2: 'assert (expr)' without '#0' is simple. Deferred form requires
  // '#0'. If HLC sets isDeferred=true, it misclassified the assert.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  EXPECT_FALSE(ia->getIsDeferred()) << "sec. 16.2 Rule 1: simple 'assert (expr)' must have isDeferred=false; "
                                       "deferred form requires '#0' keyword";
}

TEST_F(ImmediateAssertTest, Assert_IsNotFinal) {
  // sec. 16.2: 'assert (expr)' without 'final' evaluates in the active region.
  // If HLC sets isFinal=true, it misclassified the timing region.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  EXPECT_FALSE(ia->getIsFinal()) << "sec. 16.2 Rule 1: 'assert (expr)' without 'final' must have isFinal=false";
}

// ----
// sec. 16.2 Rule 2: assertion expression 'a != 0'.
// sec. 11.4.5 defines '!=' as the logical inequality operator (vpiNeqOp).
// ----
TEST_F(ImmediateAssertTest, Assert_ExpressionIsOperation) {
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  EXPECT_NE(ia->getExpr<hldb::Operation>(), nullptr)
      << "sec. 16.2 Rule 2: assertion expression 'a != 0' must be an Operation node";
}

TEST_F(ImmediateAssertTest, Assert_ExpressionIsNotEqualOperator) {
  // sec. 11.4.5: '!=' is the logical inequality operator -- vpiNeqOp.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  const auto *op = ia->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getOpType(), vpiNeqOp) << "sec. 11.4.5: '!=' must be represented as vpiNeqOp";
}

TEST_F(ImmediateAssertTest, Assert_ExpressionHasTwoOperands) {
  // '!=' is a binary operator -- exactly 2 operands.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  const auto *op = ia->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_NE(op->getOperands(), nullptr);
  EXPECT_EQ(op->getOperands()->size(), 2u) << "binary '!=' must have exactly 2 operands";
}

TEST_F(ImmediateAssertTest, Assert_LeftOperand_IsRefObj) {
  // A signal reference in an expression is a RefObj in HLDB.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  const auto *op = ia->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_GE(op->getOperands()->size(), 1u);
  EXPECT_NE(any_cast<const hldb::RefObj *>((*op->getOperands())[0]), nullptr)
      << "left operand of 'a != 0' must be a RefObj";
}

TEST_F(ImmediateAssertTest, Assert_LeftOperand_RefersToSignalA) {
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  const auto *op = ia->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_GE(op->getOperands()->size(), 1u);
  const auto *ref = any_cast<const hldb::RefObj *>((*op->getOperands())[0]);
  ASSERT_NE(ref, nullptr);
  EXPECT_EQ(ref->getName(), "a") << "left operand of 'a != 0' must reference signal 'a'";
}

TEST_F(ImmediateAssertTest, Assert_RightOperand_IsConstant) {
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  const auto *op = ia->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_GE(op->getOperands()->size(), 2u);
  EXPECT_NE(any_cast<const hldb::Constant *>((*op->getOperands())[1]), nullptr)
      << "right operand of 'a != 0' must be a Constant";
}

TEST_F(ImmediateAssertTest, Assert_RightOperand_ValueIsZero) {
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  const auto *op = ia->getExpr<hldb::Operation>();
  ASSERT_NE(op, nullptr);
  ASSERT_GE(op->getOperands()->size(), 2u);
  const auto *c = any_cast<const hldb::Constant *>((*op->getOperands())[1]);
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getValue()), "0") << "right operand of 'a != 0' must be the constant 0";
}

// ----
// sec. 16.2 Rule 3: pass action block -- $display("pass").
// The pass action executes when the assertion expression evaluates to true.
// sec. 16.2 allows a single statement without begin...end as the action block.
// $display is a system task call represented as SysTaskCall in HLDB.
// ----
TEST_F(ImmediateAssertTest, Assert_PassActionBlock_Exists) {
  // sec. 16.2: 'assert (expr) stmt' -- the statement after the expression is
  // the pass action block. It must be non-null.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  EXPECT_NE(ia->getStmt(), nullptr) << "sec. 16.2 Rule 3: 'assert (...) $display(\"pass\")' must have a "
                                       "non-null pass action block";
}

TEST_F(ImmediateAssertTest, Assert_PassActionBlock_IsSysTaskcCall) {
  // $display is a system call -- represented as SysTaskCall in HLDB.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  EXPECT_NE(ia->getStmt<hldb::SysTaskCall>(), nullptr)
      << "sec. 16.2: pass action '$display(...)' must be a SysTaskCall";
}

TEST_F(ImmediateAssertTest, Assert_PassActionBlock_Name) {
  // The system task name must be "$display".
  const auto *call = getPassCall(m_design);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), "$display") << "pass action block must be a call to '$display'";
}

TEST_F(ImmediateAssertTest, Assert_PassActionBlock_HasOneArgument) {
  // $display("pass") is called with exactly one argument.
  const auto *call = getPassCall(m_design);
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  EXPECT_EQ(call->getArguments()->size(), 1u) << "$display(\"pass\") must have exactly one argument";
}

TEST_F(ImmediateAssertTest, Assert_PassActionBlock_Arg_IsConstant) {
  const auto *c = getFirstArg(getPassCall(m_design));
  EXPECT_NE(c, nullptr) << "argument to $display(\"pass\") must be a Constant";
}

TEST_F(ImmediateAssertTest, Assert_PassActionBlock_Arg_Value) {
  // SV source: $display("pass") -- the literal string is "pass".
  const auto *c = getFirstArg(getPassCall(m_design));
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getValue()), "pass") << "$display(\"pass\"): argument value must be \"pass\"";
}

TEST_F(ImmediateAssertTest, Assert_PassActionBlock_Arg_Size) {
  // sec. 5.9: string size = number of characters x 8 bits.
  // "pass" has 4 characters -> 4 x 8 = 32 bits.
  const auto *c = getFirstArg(getPassCall(m_design));
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 32) << "sec. 5.9: \"pass\" is 4 chars x 8 bits = 32 bits";
}

TEST_F(ImmediateAssertTest, Assert_PassActionBlock_Arg_ConstType) {
  // sec. 5.9: string literals have string constant type -> vpiStringConst.
  const auto *c = getFirstArg(getPassCall(m_design));
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiStringConst)
      << "sec. 5.9: string literal \"pass\" must have constType vpiStringConst";
}

// ----
// sec. 16.2 Rule 3: fail action block (else clause) -- $display("fail").
// The fail action executes when the assertion expression evaluates to false
// (0, X, or Z). The else clause is optional; when present it is non-null.
// ----
TEST_F(ImmediateAssertTest, Assert_FailActionBlock_Exists) {
  // sec. 16.2: '... else fail_stmt' -- the else clause is the fail action block.
  // It must be non-null because the SV source includes 'else $display("fail")'.
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  EXPECT_NE(ia->getElseStmt(), nullptr) << "sec. 16.2 Rule 3: '... else $display(\"fail\")' must have a "
                                           "non-null fail action block";
}

TEST_F(ImmediateAssertTest, Assert_FailActionBlock_IsSysTaskCall) {
  const hldb::ImmediateAssert *const ia = getAssert(m_design);
  ASSERT_NE(ia, nullptr);
  EXPECT_NE(ia->getElseStmt<hldb::SysTaskCall>(), nullptr)
      << "sec. 16.2: fail action '$display(...)' must be a SysTaskCall";
}

TEST_F(ImmediateAssertTest, Assert_FailActionBlock_Name) {
  const auto *call = getFailCall(m_design);
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), "$display") << "fail action block must be a call to '$display'";
}

TEST_F(ImmediateAssertTest, Assert_FailActionBlock_HasOneArgument) {
  const auto *call = getFailCall(m_design);
  ASSERT_NE(call, nullptr);
  ASSERT_NE(call->getArguments(), nullptr);
  EXPECT_EQ(call->getArguments()->size(), 1u) << "$display(\"fail\") must have exactly one argument";
}

TEST_F(ImmediateAssertTest, Assert_FailActionBlock_Arg_IsConstant) {
  const auto *c = getFirstArg(getFailCall(m_design));
  EXPECT_NE(c, nullptr) << "argument to $display(\"fail\") must be a Constant";
}

TEST_F(ImmediateAssertTest, Assert_FailActionBlock_Arg_Value) {
  // SV source: $display("fail") -- the literal string is "fail".
  const auto *c = getFirstArg(getFailCall(m_design));
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(std::string(c->getValue()), "fail") << "$display(\"fail\"): argument value must be \"fail\"";
}

TEST_F(ImmediateAssertTest, Assert_FailActionBlock_Arg_Size) {
  // sec. 5.9: "fail" has 4 characters -> 4 x 8 = 32 bits.
  const auto *c = getFirstArg(getFailCall(m_design));
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getSize(), 32) << "sec. 5.9: \"fail\" is 4 chars x 8 bits = 32 bits";
}

TEST_F(ImmediateAssertTest, Assert_FailActionBlock_Arg_ConstType) {
  // sec. 5.9: string literal "fail" must be vpiStringConst.
  const auto *c = getFirstArg(getFailCall(m_design));
  ASSERT_NE(c, nullptr);
  EXPECT_EQ(c->getConstType(), vpiStringConst)
      << "sec. 5.9: string literal \"fail\" must have constType vpiStringConst";
}

namespace {
// Releases every VPI handle it holds when it goes out of scope (IEEE 1800-2023 38.36).
class VpiHandles final {
 public:
  VpiHandles() = default;
  VpiHandles(const VpiHandles &) = delete;
  VpiHandles &operator=(const VpiHandles &) = delete;
  ~VpiHandles() {
    for (vpiHandle handle : m_handles) vpi_release_handle(handle);
  }
  vpiHandle keep(vpiHandle handle) {
    if (handle != nullptr) m_handles.emplace_back(handle);
    return handle;
  }

 private:
  std::vector<vpiHandle> m_handles;
};

std::string_view vpiText(int32_t property, vpiHandle handle) {
  const char *const text = vpi_get_str(property, handle);
  return (text == nullptr) ? std::string_view() : std::string_view(text);
}

std::vector<vpiHandle> vpiObjects(VpiHandles &handles, int32_t type, vpiHandle ref) {
  std::vector<vpiHandle> result;
  vpiHandle iterator = vpi_iterate(type, ref);
  if (iterator == nullptr) return result;
  while (vpiHandle object = vpi_scan(iterator)) result.emplace_back(handles.keep(object));
  return result;
}

// The first object of the iteration 'type' of 'ref' whose string 'property' is 'text', or NULL.
vpiHandle vpiFind(VpiHandles &handles, int32_t type, vpiHandle ref, int32_t property, std::string_view text) {
  for (vpiHandle object : vpiObjects(handles, type, ref)) {
    if (vpiText(property, object) == text) return object;
  }
  return nullptr;
}

// The definition 'defName' reached from the design through 'relation' (vpiAllModules, ...).
vpiHandle vpiDefinition(VpiHandles &handles, const hldb::Design *design, int32_t relation, std::string_view defName) {
  return vpiFind(handles, relation, handles.keep(NewVpiHandle(design)), vpiDefName, defName);
}
}  // namespace

// --- VPI view (IEEE 1800-2023 37.55) ----

// 37.55: "initial assert (a != 0) $display("pass"); else $display("fail");" is a simple immediate
// assert: vpiExpr is the operation a != 0, vpiStmt and vpiElseStmt the two $display calls, and it is
// neither deferred nor final.
TEST_F(ImmediateAssertTest, VpiImmediateAssert) {
  VpiHandles handles;
  vpiHandle top = vpiDefinition(handles, m_design, vpiAllModules, "top");
  ASSERT_NE(top, nullptr);
  const std::vector<vpiHandle> processes = vpiObjects(handles, vpiProcess, top);
  ASSERT_EQ(processes.size(), 1u);
  vpiHandle assertion = handles.keep(vpi_handle(vpiStmt, processes[0]));
  ASSERT_NE(assertion, nullptr);
  EXPECT_EQ(vpi_get(vpiType, assertion), vpiImmediateAssert);
  EXPECT_EQ(vpi_get(vpiIsDeferred, assertion), 0);
  EXPECT_EQ(vpi_get(vpiIsFinal, assertion), 0);
  vpiHandle expr = handles.keep(vpi_handle(vpiExpr, assertion));
  ASSERT_NE(expr, nullptr);
  EXPECT_EQ(vpi_get(vpiOpType, expr), vpiNeqOp);
  vpiHandle pass = handles.keep(vpi_handle(vpiStmt, assertion));
  ASSERT_NE(pass, nullptr);
  EXPECT_EQ(vpi_get(vpiType, pass), vpiSysTaskCall);
  EXPECT_EQ(vpiText(vpiName, pass), std::string_view("$display"));
  vpiHandle fail = handles.keep(vpi_handle(vpiElseStmt, assertion));
  ASSERT_NE(fail, nullptr);
  EXPECT_EQ(vpi_get(vpiType, fail), vpiSysTaskCall);
  EXPECT_EQ(vpiText(vpiName, fail), std::string_view("$display"));
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
