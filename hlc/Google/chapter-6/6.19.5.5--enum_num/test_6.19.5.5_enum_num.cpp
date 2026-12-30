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

// Validates the HLDB graph for a module using the enum num() method:
//   module top();
//     typedef enum {a, b, c, d} e;
//     initial begin
//       e val = a;
//       int n = val.num();
//     end
//   endmodule
//
// What to check and why (IEEE 1800-2023 6.19.5.5 "Num()", p.123):
// "function int num(); The num() method returns the number of elements
// in the given enumeration." "int n = val.num();" is exactly this legal
// method call.
// The fixture is not error-free, though: "e val = a;" and "int n = val.num();" declare
// variables with an initializer in a static procedural block without "static"
// or "automatic", which IEEE 1800-2023 Sec 6.21 requires to be explicit; HLC
// reports both.
//
// Checked:
//   - design has module top
//   - module has TypedefTypespec "e" -> EnumTypespec with 4 consts (a, b, c, d)
//   - Initial -> Begin has 2 Variables (val, n) and NO assignment statements
//     (the initializers are the variables' vpiExpr, not assignment statements)
//   - val: TypedefTypespec, inline init RefObj "a" -> EnumConst
//   - n: IntTypespec ("int" keyword), inline init FuncCall "num" (prefix "val", IEEE 1800-2023 37.42)
//   - the call's vpiPrefix is RefObj "val"; the call "num" has no args
//   - the call's receiver RefObj "val" resolves to the local Variable
//
// Not checked: the call's return type (int, Sec 6.19.5.5).

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventDefinition.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/Visitor.h>
#include <hldb/begin.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/enum_const.h>
#include <hldb/enum_typespec.h>
#include <hldb/func_call.h>
#include <hldb/initial.h>
#include <hldb/int_typespec.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/scope.h>
#include <hldb/task_func.h>
#include <hldb/typedef_typespec.h>
#include <hldb/variable.h>

#include <algorithm>
#include <string_view>
#include <vector>

namespace hlc {

class EnumNumTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "6.19.5.5--enum_num.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(EnumNumTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

// ---------------------------------------------------------------------------
// Module typespec -- TypedefTypespec "e" -> EnumTypespec with 4 consts
// ---------------------------------------------------------------------------
TEST_F(EnumNumTest, TypedefEExists) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const tt = hldb::findByName<hldb::TypedefTypespec>("e", top->getTypespecs());
  ASSERT_NE(tt, nullptr);
  const hldb::Typedef *const td = tt->getTypedef();
  ASSERT_NE(td, nullptr);
  EXPECT_NE(td->getAlias()->getActual<hldb::EnumTypespec>(), nullptr);
}

TEST_F(EnumNumTest, EnumHasFourConsts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::TypedefTypespec *const tt = hldb::findByName<hldb::TypedefTypespec>("e", top->getTypespecs());
  ASSERT_NE(tt, nullptr);
  const hldb::Typedef *const td = tt->getTypedef();
  ASSERT_NE(td, nullptr);
  const hldb::EnumTypespec *const enumTs = td->getAlias()->getActual<hldb::EnumTypespec>();
  ASSERT_NE(enumTs, nullptr);
  const hldb::Enum *const e = enumTs->getEnum();
  ASSERT_NE(e, nullptr);
  ASSERT_NE(e->getEnumConsts(), nullptr);
  EXPECT_EQ(e->getEnumConsts()->size(), 4u);
  EXPECT_EQ(e->getEnumConsts()->at(0)->getName(), std::string_view("a"));
  EXPECT_EQ(e->getEnumConsts()->at(1)->getName(), std::string_view("b"));
  EXPECT_EQ(e->getEnumConsts()->at(2)->getName(), std::string_view("c"));
  EXPECT_EQ(e->getEnumConsts()->at(3)->getName(), std::string_view("d"));
}

// ---------------------------------------------------------------------------
// Begin block -- 2 variables, NO assignment statements
// ---------------------------------------------------------------------------
TEST_F(EnumNumTest, BeginHasTwoVariablesNoStmts) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = dynamic_cast<const hldb::Initial *>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  ASSERT_NE(blk->getVariables(), nullptr);
  EXPECT_EQ(blk->getVariables()->size(), 2u);
  EXPECT_TRUE(blk->getStmts() == nullptr || blk->getStmts()->empty())
      << "int n = val.num() is an inline initializer, not an assignment statement";
}

// ---------------------------------------------------------------------------
// Variable "val" -- TypedefTypespec, inline init = EnumConst "a"
// ---------------------------------------------------------------------------
TEST_F(EnumNumTest, ValVariableDeclaredWithInitA) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = dynamic_cast<const hldb::Initial *>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const val = blk->getVariables()->at(0);
  ASSERT_NE(val, nullptr);
  EXPECT_EQ(val->getName(), std::string_view("val"));
  EXPECT_NE(val->getTypespec()->getActual<hldb::TypedefTypespec>(), nullptr);
  const hldb::RefObj *const initVal = val->getExpr<hldb::RefObj>();
  ASSERT_NE(initVal, nullptr);
  EXPECT_EQ(initVal->getName(), std::string_view("a"));
  EXPECT_NE(initVal->getActual<hldb::EnumConst>(), nullptr);
}

// ---------------------------------------------------------------------------
// Variable "n" -- IntTypespec, inline init = FuncCall "num" (prefix "val", IEEE 1800-2023 37.42)
// ---------------------------------------------------------------------------
TEST_F(EnumNumTest, NVariableIsIntType) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = dynamic_cast<const hldb::Initial *>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const n = blk->getVariables()->at(1);
  ASSERT_NE(n, nullptr);
  EXPECT_EQ(n->getName(), std::string_view("n"));
  EXPECT_NE(n->getTypespec()->getActual<hldb::IntTypespec>(), nullptr)
      << "int keyword maps to IntTypespec (not IntegerTypespec)";
}

TEST_F(EnumNumTest, NInitializerIsCall) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = dynamic_cast<const hldb::Initial *>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const n = blk->getVariables()->at(1);
  ASSERT_NE(n, nullptr);
  const hldb::FuncCall *const call = n->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr)
      << "n's vpiValue should be a FuncCall (IEEE 1800-2023 37.42) (inline initializer int n = val.num())";
  EXPECT_EQ(call->getName(), std::string_view("num"));
}

TEST_F(EnumNumTest, CallReceiverAndMethod) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = dynamic_cast<const hldb::Initial *>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const n = blk->getVariables()->at(1);
  ASSERT_NE(n, nullptr);
  const hldb::FuncCall *const call = n->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr);
  const hldb::RefObj *const receiver = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(receiver, nullptr);
  EXPECT_EQ(receiver->getName(), std::string_view("val"));
  EXPECT_EQ(call->getName(), std::string_view("num"));
  EXPECT_TRUE(call->getArguments() == nullptr || call->getArguments()->empty()) << "num() takes no arguments";
}

TEST_F(EnumNumTest, CallReceiverResolvesToVariable) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = dynamic_cast<const hldb::Initial *>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const n = blk->getVariables()->at(1);
  ASSERT_NE(n, nullptr);
  const hldb::FuncCall *const call = n->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr);
  const hldb::RefObj *const receiver = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(receiver, nullptr);
  EXPECT_NE(receiver->getActual<hldb::Variable>(), nullptr)
      << "receiver RefObj 'val' in val.num() should resolve to the local Variable";
}

TEST_F(EnumNumTest, NumCallBindsToBuiltinEnumTypespec) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  const hldb::Initial *const init = dynamic_cast<const hldb::Initial *>(top->getProcesses()->at(0));
  ASSERT_NE(init, nullptr);
  const hldb::Begin *const blk = init->getStmt<hldb::Begin>();
  ASSERT_NE(blk, nullptr);
  const hldb::Variable *const n = blk->getVariables()->at(1);
  ASSERT_NE(n, nullptr);
  const hldb::FuncCall *const call = n->getExpr<hldb::FuncCall>();
  ASSERT_NE(call, nullptr);
  // IEEE 1800-2023 Sec 6.19.5.5: "num()" is an enumerated-type method. It is declared in
  // no user scope, so it can only resolve to the builtin "EnumTypespec" class.
  const hldb::TaskFunc *const tf = call->getTaskFunc();
  ASSERT_NE(tf, nullptr) << "enum.num() must bind (IEEE 1800-2023 Sec 6.19.5.5)";
  EXPECT_EQ(tf->getName(), "num");
  const hldb::ClassDefn *const owner = any_cast<hldb::ClassDefn>(tf->getParent());
  ASSERT_NE(owner, nullptr);
  EXPECT_EQ(owner->getName(), "EnumTypespec");
}

TEST_F(EnumNumTest, CompilerReportsZeroErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  // The error count is not checked: the fixture declares initialized variables without a
  // lifetime keyword, which is an error (see StaticInitializerNeedsExplicitLifetime).
}

// IEEE 1800-2023 Sec 6.21: a variable declared with an initializer in a static task, function or
// procedural block needs an explicit static (or automatic) keyword, to show whether the
// initialization runs once or on every entry.
TEST_F(EnumNumTest, StaticInitializerNeedsExplicitLifetime) {
  EXPECT_NE(findEvent(EventType::MissingLifetimeKeyword, "val", 19, 5), nullptr);
  EXPECT_NE(findEvent(EventType::MissingLifetimeKeyword, "n", 20, 7), nullptr);
}

// Collects every function call under an object.
class FuncCallCollector final : public hldb::Visitor {
 public:
  const std::vector<const hldb::FuncCall *> &getCalls() const { return m_calls; }

 protected:
  void visitFuncCall(const hldb::FuncCall *object) override { m_calls.emplace_back(object); }

 private:
  std::vector<const hldb::FuncCall *> m_calls;
};

// True when `call` is a call on the variable `receiver` that binds to the built-in enum method `method`.
static bool isEnumMethodCall(const hldb::FuncCall *call, std::string_view receiver, std::string_view method) {
  if ((call == nullptr) || (call->getName() != method)) return false;
  const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
  if ((prefix == nullptr) || (prefix->getName() != receiver) || (prefix->getActual<hldb::Variable>() == nullptr)) {
    return false;
  }
  const hldb::TaskFunc *const tf = call->getTaskFunc();
  if ((tf == nullptr) || (tf->getName() != method)) return false;
  const hldb::ClassDefn *const owner = any_cast<hldb::ClassDefn>(tf->getParent());
  return (owner != nullptr) && (owner->getName() == std::string_view("EnumTypespec"));
}

// 6.19.5.7: the standard's example iterates over an enumeration with first, name, last and next,
// written without parentheses; each binds to the built-in enum method on the variable c.
TEST_F(EnumNumTest, IterationExampleBindsTheEnumMethods) {
  const hldb::Module *const m = hldb::findByDefName<hldb::Module>("iterate", m_design->getAllModules());
  ASSERT_NE(m, nullptr);
  const hldb::Variable *const c = hldb::findByName<hldb::Variable>("c", m->getVariables());
  ASSERT_NE(c, nullptr);
  EXPECT_TRUE(isEnumMethodCall(c->getExpr<hldb::FuncCall>(), "c", "first")) << "Colors c = c.first;";

  FuncCallCollector collector;
  collector.visit(m);
  for (const char *const method : {"name", "last", "next"}) {
    const bool found = std::any_of(collector.getCalls().cbegin(), collector.getCalls().cend(),
                                   [method](const hldb::FuncCall *call) { return isEnumMethodCall(call, "c", method); });
    EXPECT_TRUE(found) << "c." << method;
  }
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
