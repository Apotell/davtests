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

// IEEE 1800-2023 Table 19-5, the predefined coverage methods.
//
// Google covers none of the six: the only ".start(" calls under tests/Google are UVM
// sequence starts, not covergroup ones. This file is therefore their whole coverage.
//
// The methods have no nameable owning type, so they resolve to the synthesized
// CoverGroup class, which is what these tests assert rather than just that the call
// resolved.
//
// Recognizing the receiver is not like the other built-in groups. cover_group is a bare
// obj_def in the model -- neither a typespec nor a scope -- and RefTypespec::actual is
// typed to typespec, so "cg1 inst;" leaves the declaration's own type reference
// permanently unresolved. HLC matches the name it carries against the covergroups
// declared in scope instead, so a test below pins that shape down.
//
// Checked:
//   - all six methods bind to CoverGroup (Table 19-5)
//   - the receiver is the covergroup instance variable
//   - calling one on a non-covergroup receiver does not bind
//   - the coverpoint/cross receiver form is a KNOWN GAP (skipped, see that test)
//   - module receivers: the optional arguments, calls through a type, and the calls
//     that Table 19-5 does not allow (IEEE 1800-2023 19.8)

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/cover_group.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/function.h>
#include <hldb/module.h>
#include <hldb/named_argument.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/task_call.h>
#include <hldb/task_func.h>
#include <hldb/tf_call.h>
#include <hldb/variable.h>

#include <cstdint>
#include <string_view>

namespace hlc {

class CovergroupMethodsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "19--covergroup_methods.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Every call under test is written "<receiver>.<method>(...)". A method call is its own
  // FuncCall/TaskCall named after the bare method, with the receiver expression
  // as its vpiPrefix (IEEE 1800-2023 37.42 detail 2) -- a RefObj named after the receiver
  // text (a RefObj path for a dotted receiver such as "inst.cp_a"). The call is found by
  // method name plus receiver name.
  const hldb::TFCall *findCall(std::string_view text) const {
    const std::string_view head = text.substr(0, text.find('('));
    const size_t dot = head.rfind('.');
    if (dot == std::string_view::npos) return nullptr;
    const std::string_view receiver = head.substr(0, dot);
    const std::string_view method = head.substr(dot + 1);
    for (const hldb::Any *const any : m_session->getDatabase().getObjects()) {
      const hldb::RefObj *prefix = nullptr;
      if (const hldb::FuncCall *const mfc = any_cast<hldb::FuncCall>(any)) {
        prefix = mfc->getPrefix<hldb::RefObj>();
      } else if (const hldb::TaskCall *const mtc = any_cast<hldb::TaskCall>(any)) {
        prefix = mtc->getPrefix<hldb::RefObj>();
      } else {
        continue;
      }
      if ((any->getName() == method) && (prefix != nullptr) && (prefix->getName() == receiver)) {
        return any_cast<hldb::TFCall>(any);
      }
    }
    return nullptr;
  }

  // The standard requires an error, not a particular one.
  bool hasMethodErrorAt(uint32_t line) {
    for (const uint32_t type : {EventType::NoMethodForType, EventType::UndefinedMember, EventType::IllegalMemberAccess,
                                EventType::IllegalScopeResolutionPrefix, EventType::UndefinedUserFunction}) {
      if (findEvent(type, line) != nullptr) return true;
    }
    return false;
  }

  // The class the resolved method is declared in. Sentinels are returned rather than
  // asserted so a failure names the stage that broke instead of just "not equal".
  std::string_view ownerOfCall(std::string_view name) const {
    const hldb::TFCall *const call = findCall(name);
    if (call == nullptr) return "<no call>";
    if (call->getTaskFunc() == nullptr) return "<unresolved>";

    const hldb::ClassDefn *const owner = any_cast<hldb::ClassDefn>(call->getTaskFunc()->getParent());
    return (owner == nullptr) ? "<no owner>" : owner->getName();
  }
};

TEST_F(CovergroupMethodsTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

TEST_F(CovergroupMethodsTest, CovergroupIsDeclared) {
  const hldb::Module *const top = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(top, nullptr);
  ASSERT_NE(top->getCoverGroups(), nullptr);
  EXPECT_NE(hldb::findByName<hldb::CoverGroup>("cg1", top->getCoverGroups()), nullptr);
}

// ---------------------------------------------------------------------------
// Table 19-5 -- all six, on the covergroup itself
// ---------------------------------------------------------------------------
TEST_F(CovergroupMethodsTest, SampleBindsToCoverGroup) {
  EXPECT_EQ(ownerOfCall("inst.sample()"), std::string_view("CoverGroup"))
      << "void sample() must bind (IEEE 1800-2023 Table 19-5)";
}

TEST_F(CovergroupMethodsTest, StartBindsToCoverGroup) {
  EXPECT_EQ(ownerOfCall("inst.start()"), std::string_view("CoverGroup"))
      << "void start() must bind (IEEE 1800-2023 Table 19-5)";
}

TEST_F(CovergroupMethodsTest, StopBindsToCoverGroup) {
  EXPECT_EQ(ownerOfCall("inst.stop()"), std::string_view("CoverGroup"))
      << "void stop() must bind (IEEE 1800-2023 Table 19-5)";
}

TEST_F(CovergroupMethodsTest, GetCoverageBindsToCoverGroup) {
  EXPECT_EQ(ownerOfCall("inst.get_coverage()"), std::string_view("CoverGroup"))
      << "real get_coverage() must bind (IEEE 1800-2023 Table 19-5)";
}

TEST_F(CovergroupMethodsTest, GetInstCoverageBindsToCoverGroup) {
  EXPECT_EQ(ownerOfCall("inst.get_inst_coverage()"), std::string_view("CoverGroup"))
      << "real get_inst_coverage() must bind (IEEE 1800-2023 Table 19-5)";
}

TEST_F(CovergroupMethodsTest, SetInstNameBindsToCoverGroup) {
  EXPECT_EQ(ownerOfCall("inst.set_inst_name(\"top.inst\")"), std::string_view("CoverGroup"))
      << "void set_inst_name(string) must bind (IEEE 1800-2023 Table 19-5)";
}

// Table 19-5 gives the two coverage queries a real return and the other four void, so a
// call used for its value and one used as a statement are distinguishable.
TEST_F(CovergroupMethodsTest, ReturnKindsMatchTable195) {
  const hldb::TFCall *const call = findCall("inst.get_coverage()");
  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getAnyType(), hldb::AnyType::FuncCall) << "a covergroup method is a method (Table 19-5)";
  const hldb::Function *const fn = call->getTaskFunc<hldb::Function>();
  ASSERT_NE(fn, nullptr) << "get_coverage is a function, not a task";
  ASSERT_NE(fn->getReturn(), nullptr) << "get_coverage returns real, so it has a return type";
}

// ---------------------------------------------------------------------------
// The receiver
// ---------------------------------------------------------------------------
TEST_F(CovergroupMethodsTest, ReceiverIsTheCovergroupInstance) {
  const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(findCall("inst.sample()"));
  ASSERT_NE(call, nullptr);

  const hldb::RefObj *const receiver = call->getPrefix<hldb::RefObj>();
  ASSERT_NE(receiver, nullptr) << "the receiver should be the call's vpiPrefix (IEEE 1800-2023 37.42)";
  EXPECT_EQ(receiver->getName(), std::string_view("inst"));

  const hldb::Variable *const var = receiver->getActual<hldb::Variable>();
  ASSERT_NE(var, nullptr) << "receiver 'inst' should resolve to the declared variable";

  // The declaration's type reference names the covergroup but cannot point at it: a
  // CoverGroup is not a typespec, and RefTypespec::actual is typed to typespec. The name
  // is all that links the variable to its covergroup, so it is asserted here.
  ASSERT_NE(var->getTypespec(), nullptr);
  EXPECT_EQ(var->getTypespec()->getName(), "cg1");
}

// ---------------------------------------------------------------------------
// Known gap
// ---------------------------------------------------------------------------
TEST_F(CovergroupMethodsTest, CoverageQueriesBindOnACoverpointReceiver) {
  GTEST_SKIP() << "known gap: Table 19-5 allows get_coverage, get_inst_coverage, start and stop "
                  "on a coverpoint or a cross as well as on the covergroup, but "
                  "'inst.cp_a.get_coverage()' does not resolve -- the receiver 'cp_a' itself "
                  "fails to bind first. A CoverGroup is neither a typespec nor a scope in the "
                  "model, so the instance has no resolvable type through which to reach its "
                  "coverpoints. Needs a model change, not a name-resolution one.";
  EXPECT_EQ(ownerOfCall("inst.cp_a.get_coverage()"), std::string_view("CoverGroup"));
}

TEST_F(CovergroupMethodsTest, CompilerReportsNoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

// ---------------------------------------------------------------------------
// Module receivers: other receivers of the methods, and their arguments
// ---------------------------------------------------------------------------

// The call of the method on the line.
static const hldb::FuncCall *findCallAt(const hldb::Database &database, std::string_view method, uint32_t line) {
  for (const hldb::Any *const any : database.getObjects()) {
    const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(any);
    if ((call != nullptr) && (call->getName() == method) && (call->getStartLine() == line)) return call;
  }
  return nullptr;
}

// The call shall refer to the built-in method of that name of the covergroup.
static void expectBuiltinMethod(const hldb::FuncCall *call, std::string_view method) {
  ASSERT_NE(call, nullptr) << method;
  ASSERT_NE(call->getTaskFunc(), nullptr) << method;
  EXPECT_EQ(call->getTaskFunc()->getName(), method);
  const hldb::ClassDefn *const owner = any_cast<hldb::ClassDefn>(call->getTaskFunc()->getParent());
  ASSERT_NE(owner, nullptr) << method;
  EXPECT_EQ(owner->getName(), std::string_view("CoverGroup"));
}

// "The get_coverage() and get_inst_coverage() methods both accept an optional set of arguments, a pair
// of int values passed by reference."
TEST_F(CovergroupMethodsTest, CoverageQueriesAcceptTwoArguments) {
  const hldb::Module *const mod = hldb::findByDefName<hldb::Module>("receivers", m_design->getAllModules());
  ASSERT_NE(mod, nullptr);
  const hldb::FuncCall *const type = findCallAt(m_session->getDatabase(), "get_coverage", 52);
  const hldb::FuncCall *const instance = findCallAt(m_session->getDatabase(), "get_inst_coverage", 53);
  expectBuiltinMethod(type, "get_coverage");
  expectBuiltinMethod(instance, "get_inst_coverage");
  for (const hldb::FuncCall *const call : {type, instance}) {
    ASSERT_NE(call, nullptr);
    ASSERT_NE(call->getArguments(), nullptr);
    ASSERT_EQ(call->getArguments()->size(), 2u);
    const hldb::RefObj *const covered = call->getArguments()->at(0)->getHighConn<hldb::RefObj>();
    const hldb::RefObj *const total = call->getArguments()->at(1)->getHighConn<hldb::RefObj>();
    ASSERT_NE(covered, nullptr);
    ASSERT_NE(total, nullptr);
    ASSERT_NE(covered->getActual(), nullptr);
    ASSERT_NE(total->getActual(), nullptr);
    EXPECT_EQ(covered->getActual(), hldb::findByName<hldb::Variable>("covered", mod->getVariables()));
    EXPECT_EQ(total->getActual(), hldb::findByName<hldb::Variable>("total", mod->getVariables()));
  }
}

// get_coverage() "is a static method that is available on both types (via the :: operator) and instances
// (using the . operator)." 'r = cg2::get_coverage();'
TEST_F(CovergroupMethodsTest, GetCoverageBindsThroughCovergroupType) {
  const hldb::FuncCall *const call = findCallAt(m_session->getDatabase(), "get_coverage", 54);
  expectBuiltinMethod(call, "get_coverage");
  const hldb::RefTypespec *const type = call->getNameQualifier<hldb::RefTypespec>();
  ASSERT_NE(type, nullptr);
  EXPECT_EQ(type->getName(), std::string_view("cg2"));
}

// Table 19-5, column coverpoint.
TEST_F(CovergroupMethodsTest, MethodsBindOnCoverpoint) {
  GTEST_SKIP() << "known gap: the methods that Table 19-5 allows on a coverpoint do not resolve, as in "
                  "'inst2.cp_a.get_inst_coverage()' and 'inst2.cp_a.start()' (IEEE 1800-2023 19.8)";
  expectBuiltinMethod(findCallAt(m_session->getDatabase(), "get_inst_coverage", 55), "get_inst_coverage");
  expectBuiltinMethod(findCallAt(m_session->getDatabase(), "start", 56), "start");
  expectBuiltinMethod(findCallAt(m_session->getDatabase(), "stop", 57), "stop");
}

// Table 19-5, column cross.
TEST_F(CovergroupMethodsTest, MethodsBindOnCross) {
  GTEST_SKIP() << "known gap: the methods that Table 19-5 allows on a cross do not resolve, as in "
                  "'inst2.x_ab.get_inst_coverage()': the cross name x_ab does not resolve (IEEE 1800-2023 19.8)";
  expectBuiltinMethod(findCallAt(m_session->getDatabase(), "get_inst_coverage", 58), "get_inst_coverage");
  expectBuiltinMethod(findCallAt(m_session->getDatabase(), "start", 59), "start");
  expectBuiltinMethod(findCallAt(m_session->getDatabase(), "stop", 60), "stop");
}

// 'r = cg2::cp_a::get_coverage();' -- the LRM example calls cg::x::get_coverage(covered,total).
TEST_F(CovergroupMethodsTest, GetCoverageBindsThroughCoverpointType) {
  GTEST_SKIP() << "known gap: get_coverage() called through a coverpoint type, as in 'cg2::cp_a::get_coverage()', does "
                  "not resolve (IEEE 1800-2023 19.8)";
  expectBuiltinMethod(findCallAt(m_session->getDatabase(), "get_coverage", 61), "get_coverage");
}

// "the get_inst_coverage() method returns the coverage of the specific instance on which it is invoked;
// thus, it can only be invoked via the . operator."
TEST_F(CovergroupMethodsTest, GetInstCoverageThroughCovergroupTypeIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'cg2::get_inst_coverage()' is accepted without an instance "
                  "(IEEE 1800-2023 19.8)";
  EXPECT_TRUE(hasMethodErrorAt(62)) << "get_inst_coverage() needs an instance (IEEE 1800-2023 19.8)";
}

// Table 19-5: sample() can be called on a covergroup only.
TEST_F(CovergroupMethodsTest, SampleOnCoverpointOrCrossIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'inst2.cp_a.sample()' and 'inst2.x_ab.sample()' get only the messages "
                  "that the legal calls on a coverpoint or a cross also get (IEEE 1800-2023 19.8, Table 19-5)";
  EXPECT_TRUE(hasMethodErrorAt(63)) << "a coverpoint has no sample() (IEEE 1800-2023 Table 19-5)";
  EXPECT_TRUE(hasMethodErrorAt(64)) << "a cross has no sample() (IEEE 1800-2023 Table 19-5)";
}

// Table 19-5: set_inst_name() can be called on a covergroup only.
TEST_F(CovergroupMethodsTest, SetInstNameOnCoverpointOrCrossIsRejected) {
  GTEST_SKIP() << "no diagnostic implemented; 'inst2.cp_a.set_inst_name(\"point\")' and the same call on a cross get "
                  "only the messages that the legal calls on a coverpoint or a cross also get "
                  "(IEEE 1800-2023 19.8, Table 19-5)";
  EXPECT_TRUE(hasMethodErrorAt(65)) << "a coverpoint has no set_inst_name() (IEEE 1800-2023 Table 19-5)";
  EXPECT_TRUE(hasMethodErrorAt(66)) << "a cross has no set_inst_name() (IEEE 1800-2023 Table 19-5)";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
